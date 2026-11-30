"""Unit I3: build the symbol database and units.json from the pinned ELF.

Sources, in order of authority:
  1. .eh_frame FDEs   - compiler-emitted [start, end) for every function,
                        including unexported statics.
  2. .dynsym          - exported names (-rdynamic): mangled C++ signatures,
                        globals, vtables, typeinfo.
  3. _start / .init_array - main(), CRT helpers, static initialisers.
  4. capstone sweep   - direct call/jmp targets: call graph + hookability.

Outputs (both generated, git-ignored):
  build/symbols.db  - SQLite: functions, symbols, vtable_slots, edges, padding, gaps
  build/units.json  - one entry per function: category, hookability, status

Usage: uv run tools/symbols.py [--out build]
"""

from __future__ import annotations

import argparse
import json
import os
import re
import sqlite3
import struct
import subprocess
import sys
import time
from bisect import bisect_right
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

from capstone import CS_ARCH_X86, CS_MODE_64, Cs
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from elftools.elf.sections import SymbolTableSection

import wbre_config

SCHEMA_VERSION = 1
PATCH_WINDOW = 5  # bytes overwritten by a jmp rel32
CATEGORIES = ("game", "havok", "std", "static_init", "crt", "plt", "unknown")
NOP_MNEMONICS = {"nop", "int3", "xchg"}  # xchg r, r (e.g. 66 90) only
BRANCH_RE = re.compile(r"^(j[a-z]+|call|loop[a-z]*)$")


# ----------------------------------------------------------------- ELF access
class Image:
    def __init__(self, path: Path):
        self.f = path.open("rb")
        self.elf = ELFFile(self.f)
        self.section_list = list(self.elf.iter_sections())
        self.sections = {s.name: s for s in self.section_list}
        self.exec_sections = [
            s for s in self.section_list if s["sh_flags"] & 0x4 and s["sh_type"] == "SHT_PROGBITS"
        ]
        self._ranges = sorted(
            (s["sh_addr"], s["sh_addr"] + s["sh_size"], s)
            for s in self.section_list
            if s["sh_addr"] and s["sh_type"] != "SHT_NOBITS"
        )
        self._range_starts = [r[0] for r in self._ranges]
        self._data = {}

    def data(self, name: str) -> bytes:
        if name not in self._data:
            self._data[name] = self.sections[name].data()
        return self._data[name]

    def section_of(self, addr: int):
        i = bisect_right(self._range_starts, addr) - 1
        if i >= 0 and addr < self._ranges[i][1]:
            return self._ranges[i][2]
        return None

    def read(self, addr: int, n: int) -> bytes:
        s = self.section_of(addr)
        if s is None:
            return b""
        off = addr - s["sh_addr"]
        return self.data(s.name)[off : off + n]


# --------------------------------------------------------------- .eh_frame
def parse_fdes(img: Image) -> list[tuple[int, int]]:
    """Return sorted (start, size) for every FDE. Assumes pointer encoding
    0x1b (pcrel|sdata4), which is checked for every CIE."""
    sec = img.sections[".eh_frame"]
    data, base = img.data(".eh_frame"), sec["sh_addr"]
    cie_ok: dict[int, bool] = {}
    out = []
    off = 0
    while off + 4 <= len(data):
        (length,) = struct.unpack_from("<I", data, off)
        if length == 0:
            break
        if length == 0xFFFFFFFF:
            raise SystemExit("64-bit eh_frame entries not supported")
        (cie_id,) = struct.unpack_from("<I", data, off + 4)
        if cie_id == 0:
            cie_ok[off] = _cie_fde_encoding(data, off) == 0x1B
        else:
            cie_off = off + 4 - cie_id
            if not cie_ok.get(cie_off):
                raise SystemExit(f"FDE at +{off:#x} uses an unsupported CIE")
            (pc_rel,) = struct.unpack_from("<i", data, off + 8)
            (pc_range,) = struct.unpack_from("<I", data, off + 12)
            start = base + off + 8 + pc_rel
            if pc_range:
                out.append((start, pc_range))
        off += 4 + length
    out.sort()
    return out


def _cie_fde_encoding(data: bytes, off: int) -> int | None:
    p = off + 9  # length(4) id(4) version(1)
    end = data.index(b"\0", p)
    aug = data[p:end].decode()
    p = end + 1
    p = _skip_uleb(data, p)  # code alignment
    p = _skip_uleb(data, p)  # data alignment (sleb, same width rule)
    p += 1  # return address register (v1)
    if not aug.startswith("z"):
        return None
    p = _skip_uleb(data, p)  # augmentation data length
    for ch in aug[1:]:
        if ch == "R":
            return data[p]
        if ch == "P":
            enc = data[p]
            p += 1 + _EH_PE_SIZE[enc & 0x0F]
        elif ch == "L":
            p += 1
    return None


# DW_EH_PE format nibble -> encoded size (absptr is 8 on x86-64)
_EH_PE_SIZE = {0x0: 8, 0x2: 2, 0x3: 4, 0x4: 8, 0xA: 2, 0xB: 4, 0xC: 8}


def _skip_uleb(data: bytes, p: int) -> int:
    while data[p] & 0x80:
        p += 1
    return p + 1


# ------------------------------------------------------------------ symbols
def read_dynsym(img: Image) -> list[dict]:
    syms = []
    for sec in img.elf.iter_sections():
        if not isinstance(sec, SymbolTableSection):
            continue
        for s in sec.iter_symbols():
            if s["st_shndx"] == "SHN_UNDEF" or not s.name or not s["st_value"]:
                continue
            syms.append(
                {
                    "addr": s["st_value"],
                    "size": s["st_size"],
                    "name": s.name,
                    "type": s["st_info"]["type"].replace("STT_", "").lower(),
                    "bind": s["st_info"]["bind"].replace("STB_", "").lower(),
                }
            )
    uniq = {(s["addr"], s["name"]): s for s in syms}  # .symtab + .dynsym overlap
    return sorted(uniq.values(), key=lambda s: (s["addr"], s["name"]))


def demangle_all(names: list[str]) -> dict[str, str]:
    uniq = sorted(set(names))
    res = subprocess.run(
        ["c++filt"], input="\n".join(uniq) + "\n", capture_output=True, text=True, check=True
    )
    out = res.stdout.split("\n")[: len(uniq)]
    return dict(zip(uniq, out, strict=True))


def plt_names(img: Image) -> dict[int, str]:
    """PLT slot i+1 corresponds to .rela.plt entry i (lazy-binding layout)."""
    rela = img.sections.get(".rela.plt")
    plt = img.sections.get(".plt")
    if not isinstance(rela, RelocationSection) or plt is None:
        return {}
    symtab = img.elf.get_section(rela["sh_link"])
    if not isinstance(symtab, SymbolTableSection):
        return {}
    names = {}
    for i, r in enumerate(rela.iter_relocations()):
        sym = symtab.get_symbol(r["r_info_sym"])
        names[plt["sh_addr"] + 16 * (i + 1)] = sym.name
    return names


# ------------------------------------------------------------ classification
def first_component(dem: str) -> str:
    """Outermost namespace/class of a demangled name, ignoring return type,
    template arguments and parameters."""
    for prefix in (
        "non-virtual thunk to ",
        "virtual thunk to ",
        "covariant return thunk to ",
        "guard variable for ",
        "transaction clone for ",
    ):
        dem = dem.removeprefix(prefix)
    dem = dem.replace("(anonymous namespace)::", "")
    dem = re.sub(r"operator(<<=|>>=|<<|>>|<=|>=|->\*?|<|>)", "operator", dem)
    out, depth = [], 0
    for ch in dem:
        if ch == "<":
            depth += 1
        elif ch == ">":
            depth -= 1
        elif depth == 0:
            if ch == "(":
                break
            out.append(ch)
    head = re.sub(r"operator\s+", "operator_", "".join(out)).rsplit(" ", 1)[-1]
    return head.split("::")[0]


def classify_name(dem: str) -> str:
    c = first_component(dem)
    if c == "std" or c.startswith(("__gnu_cxx", "__cxxabiv1")):
        return "std"
    if re.match(r"^_?(hk[A-Za-z0-9_]|HK_)", c):
        return "havok"
    return "game"


# --------------------------------------------------------- capstone sweep
_WORK: dict = {}


def _init_worker(path: str):
    img = Image(Path(path))
    _WORK["img"] = img
    _WORK["cs"] = Cs(CS_ARCH_X86, CS_MODE_64)


def _sweep(funcs: list[tuple[int, int]]) -> list[tuple[int, list, bool]]:
    img, cs = _WORK["img"], _WORK["cs"]
    out = []
    for start, size in funcs:
        code = img.read(start, size)
        targets, decoded = [], 0
        for addr, isz, mnem, ops in cs.disasm_lite(code, start):
            decoded += isz
            if BRANCH_RE.match(mnem) and ops.startswith("0x"):
                targets.append((addr, int(ops, 16), "call" if mnem == "call" else "jmp"))
        out.append((start, targets, decoded == size))
    return out


def sweep_all(path: Path, funcs: list[tuple[int, int]]) -> dict[int, tuple]:
    jobs = os.cpu_count() or 1
    chunks = [funcs[i :: jobs * 4] for i in range(jobs * 4)]
    res = {}
    with ProcessPoolExecutor(jobs, initializer=_init_worker, initargs=(str(path),)) as ex:
        for part in ex.map(_sweep, chunks):
            for start, targets, clean in part:
                res[start] = (targets, clean)
    return res


def is_padding(cs: Cs, code: bytes, addr: int) -> bool:
    if not code.strip(b"\0"):
        return True
    n = 0
    for _, isz, mnem, ops in cs.disasm_lite(code, addr):
        if mnem not in NOP_MNEMONICS or (mnem == "xchg" and len(set(ops.split(", "))) != 1):
            return False
        n += isz
    return n == len(code)


# _start passes these to __libc_start_main (non-PIE: mov imm; PIE: lea [rip+d])
START_ARGS = {"rdi": "main", "rcx": "__libc_csu_init", "r8": "__libc_csu_fini"}
_REG64 = {"edi": "rdi", "ecx": "rcx", "r8d": "r8", "rdi": "rdi", "rcx": "rcx", "r8": "r8"}
_START_IMM = re.compile(r"(\w+), 0x([0-9a-f]+)$")
_START_LEA = re.compile(r"(\w+), \[rip ([+-]) 0x([0-9a-f]+)\]$")


def start_args(cs: Cs, code: bytes, entry: int) -> list[tuple[int, int, str]]:
    out = []
    for addr, isz, mnem, ops in cs.disasm_lite(code, entry):
        if mnem in ("mov", "movabs") and (m := _START_IMM.match(ops)):
            reg, target = m.group(1), int(m.group(2), 16)
        elif mnem == "lea" and (m := _START_LEA.match(ops)):
            disp = int(m.group(3), 16) * (1 if m.group(2) == "+" else -1)
            reg, target = m.group(1), addr + isz + disp
        else:
            continue
        if reg in _REG64:
            out.append((addr, target, _REG64[reg]))
    return out


# --------------------------------------------------------------------- main
def build(binary: Path, sha256: str) -> tuple[dict, dict]:
    t0 = time.monotonic()

    def lap(what: str) -> None:
        print(f"[{time.monotonic() - t0:6.1f}s] {what}", file=sys.stderr)

    img = Image(binary)
    cs = Cs(CS_ARCH_X86, CS_MODE_64)

    syms = read_dynsym(img)
    dem = demangle_all([s["name"] for s in syms])
    for s in syms:
        s["demangled"] = dem[s["name"]]
        sec = img.section_of(s["addr"])
        s["section"] = sec.name if sec else None

    lap(f"dynsym: {len(syms)} symbols")
    fdes = parse_fdes(img)
    lap(f"eh_frame: {len(fdes)} FDEs")
    text_secs = [s for s in img.exec_sections if s.name == ".text" or s.name.startswith(".text_init")]

    funcs: dict[int, dict] = {}
    for start, size in fdes:
        sec = img.section_of(start)
        funcs[start] = {
            "addr": start,
            "size": size,
            "section": sec.name if sec else None,
            "names": [],
            "sources": ["eh_frame"],
            "flags": [],
        }

    for s in syms:
        if s["type"] != "func" or s["section"] is None:
            continue
        if s["section"] in (".plt", ".plt.got", ".init", ".fini"):
            continue
        f = funcs.get(s["addr"])
        if f is None:
            funcs[s["addr"]] = f = {
                "addr": s["addr"],
                "size": s["size"],
                "section": s["section"],
                "names": [],
                "sources": [],
                "flags": [],
            }
        if "dynsym" not in f["sources"]:
            f["sources"].append("dynsym")
        f["names"].append(s["name"])
        if s["size"] and s["size"] != f["size"]:
            f["flags"].append(f"size_mismatch_dynsym:{s['size']}")

    # _start -> main, __libc_csu_init/fini (x86-64 glibc crt1 layout)
    entry = img.elf.header["e_entry"]
    special = {entry: "_start"}
    code = img.read(entry, 64)
    for _, target, reg in start_args(cs, code, entry):
        special[target] = START_ARGS[reg]
    for addr, name in special.items():
        f = funcs.get(addr)
        if f is not None and not f["names"]:
            f["names"].append(name)
            f["flags"].append("name_from_start")

    # static initialisers
    ia = img.sections.get(".init_array")
    init_targets = set()
    if ia is not None:
        raw = img.data(".init_array")
        init_targets = {struct.unpack_from("<Q", raw, i)[0] for i in range(0, len(raw), 8)}
    for a in init_targets:
        if a in funcs:
            funcs[a]["flags"].append("static_init")

    ordered = sorted(funcs.values(), key=lambda f: f["addr"])
    starts = [f["addr"] for f in ordered]

    # ---- category
    crt_names = {"_start", "main", "__libc_csu_init", "__libc_csu_fini"}
    for f in ordered:
        if f["names"]:
            n = f["names"][0]
            f["demangled"] = dem.get(n, n)
            f["category"] = "crt" if n in crt_names - {"main"} else classify_name(f["demangled"])
        else:
            f["demangled"] = None
            f["category"] = None
    # neighbour inference for unnamed functions (linker keeps each object's
    # code contiguous, so a static between two Havok functions is Havok)
    prev_named, next_named = [None] * len(ordered), [None] * len(ordered)
    for idxs, store in ((range(len(ordered)), prev_named), (range(len(ordered) - 1, -1, -1), next_named)):
        last = None
        for i in idxs:
            f = ordered[i]
            if last is not None and last["section"] != f["section"]:
                last = None
            store[i] = last["category"] if last else None
            if f["names"]:
                last = f
    for i, f in enumerate(ordered):
        if f["category"] is not None:
            continue
        if "static_init" in f["flags"]:
            f["category"] = "static_init"  # _GLOBAL__sub_I_*, ~one per TU
            continue
        prev, nxt = prev_named[i], next_named[i]
        if prev is not None and prev == nxt and prev != "crt":
            f["category"] = prev
            f["flags"].append("category_inferred")
        else:
            f["category"] = "unknown"

    # ---- coverage: padding + gaps over .text / .text_init.*
    # crtbegin.o helpers (deregister/register_tm_clones, __do_global_dtors_aux,
    # frame_dummy) follow _start and carry no FDEs: a known CRT region.
    start_f = funcs.get(entry)
    crt_after = start_f["addr"] + start_f["size"] if start_f else None
    padding, gaps, overlaps, crt_regions = [], [], [], []
    for sec in text_secs:
        lo, hi = sec["sh_addr"], sec["sh_addr"] + sec["sh_size"]
        cur = lo
        for f in ordered:
            if f["section"] != sec.name:
                continue
            if f["addr"] < cur:
                overlaps.append((f["addr"], cur))
            elif f["addr"] > cur:
                seg = img.read(cur, f["addr"] - cur)
                if is_padding(cs, seg, cur):
                    padding.append((cur, f["addr"] - cur))
                elif cur == crt_after:
                    crt_regions.append((cur, f["addr"] - cur))
                else:
                    gaps.append((cur, f["addr"] - cur))
            cur = max(cur, f["addr"] + f["size"])
        if cur < hi:
            seg = img.read(cur, hi - cur)
            (padding if is_padding(cs, seg, cur) else gaps).append((cur, hi - cur))

    lap("categories + coverage")
    # ---- sweep: edges + hookability
    sweep = sweep_all(binary, [(f["addr"], f["size"]) for f in ordered])
    lap("capstone sweep")
    edges = []
    window_hits: dict[int, set] = {}
    interior: dict[int, int] = {}
    for f in ordered:
        targets, clean = sweep[f["addr"]]
        if not clean:
            f["flags"].append("disasm_desync")
        for src, dst, kind in targets:
            i = bisect_right(starts, dst) - 1
            if i < 0:
                continue
            g = ordered[i]
            if not (g["addr"] <= dst < g["addr"] + g["size"]):
                continue
            if g is f:
                if 0 < dst - g["addr"] < PATCH_WINDOW:
                    window_hits.setdefault(g["addr"], set()).add(src)
                continue
            edges.append((f["addr"], src, dst, g["addr"], kind))
            off = dst - g["addr"]
            if off:
                interior[g["addr"]] = interior.get(g["addr"], 0) + 1
                if off < PATCH_WINDOW:
                    window_hits.setdefault(g["addr"], set()).add(src)
    # PLT / .init / .fini entries are external or CRT, not hook targets
    for f in ordered:
        reasons = []
        if f["size"] < PATCH_WINDOW:
            reasons.append("too_small")
        if f["addr"] in window_hits:
            reasons.append("branch_into_patch_window")
        if "disasm_desync" in f["flags"]:
            reasons.append("disasm_desync")
        f["hookable"] = not reasons
        f["unhookable_reasons"] = reasons
        if f["addr"] in interior:
            f["interior_entries"] = interior[f["addr"]]

    # ---- vtables
    vtables, vslots = [], []
    func_set = set(starts)
    for s in syms:
        if s["name"].startswith("_ZTV") and s["size"] >= 16:
            raw = img.read(s["addr"], s["size"])
            words = [struct.unpack_from("<q", raw, i)[0] for i in range(0, len(raw) - 7, 8)]
            vtables.append((s["addr"], s["size"], s["name"], s["demangled"]))
            for idx, w in enumerate(words):
                vslots.append((s["addr"], idx, w, w if w in func_set else None))

    # ---- assemble units.json
    plt = plt_names(img)
    units = []
    for f in ordered:
        u = {
            "addr": f"{f['addr']:#x}",
            "size": f["size"],
            "section": f["section"],
            "symbol": f["names"][0] if f["names"] else None,
            "aliases": f["names"][1:],
            "demangled": f["demangled"],
            "category": f["category"],
            "sources": f["sources"],
            "hookable": f["hookable"],
            "unhookable_reasons": f["unhookable_reasons"],
            "flags": sorted(set(f["flags"])),
            "tu": None,
            "level": "none",
        }
        if "interior_entries" in f:
            u["interior_entries"] = f["interior_entries"]
        units.append(u)

    counts = {c: 0 for c in CATEGORIES}
    bytes_by = {c: 0 for c in CATEGORIES}
    for f in ordered:
        counts[f["category"]] += 1
        bytes_by[f["category"]] += f["size"]
    stats = {
        "functions": len(ordered),
        "fdes": len(fdes),
        "named": sum(1 for f in ordered if f["names"]),
        "by_category": counts,
        "bytes_by_category": bytes_by,
        "unhookable": sum(1 for f in ordered if not f["hookable"]),
        "padding_bytes": sum(n for _, n in padding),
        "gaps": len(gaps),
        "gap_bytes": sum(n for _, n in gaps),
        "overlaps": len(overlaps),
        "plt_entries": len(plt),
        "crt_region_bytes": sum(n for _, n in crt_regions),
        "unhookable_by_category": {
            c: sum(1 for f in ordered if not f["hookable"] and f["category"] == c) for c in CATEGORIES
        },
        "call_edges": len(edges),
        "vtables": len(vtables),
    }
    doc = {
        "schema": SCHEMA_VERSION,
        "target": {"binary": binary.name, "sha256": sha256},
        "generated_by": "tools/symbols.py",
        "stats": stats,
        "functions": units,
    }
    db = {
        "syms": syms,
        "funcs": ordered,
        "edges": edges,
        "padding": padding,
        "crt_regions": crt_regions,
        "gaps": gaps,
        "overlaps": overlaps,
        "vtables": vtables,
        "vslots": vslots,
        "plt": plt,
        "stats": stats,
    }
    return doc, db


def write_db(path: Path, db: dict) -> None:
    if path.exists():
        path.unlink()
    con = sqlite3.connect(path)
    con.executescript("""
    CREATE TABLE meta(key TEXT PRIMARY KEY, value TEXT);
    CREATE TABLE functions(addr INTEGER PRIMARY KEY, size INTEGER, section TEXT,
        symbol TEXT, demangled TEXT, category TEXT, hookable INTEGER,
        unhookable_reasons TEXT, flags TEXT, sources TEXT, aliases TEXT);
    CREATE TABLE symbols(addr INTEGER, size INTEGER, name TEXT, demangled TEXT,
        type TEXT, bind TEXT, section TEXT);
    CREATE TABLE plt(addr INTEGER PRIMARY KEY, name TEXT);
    CREATE TABLE edges(src_func INTEGER, src_insn INTEGER, target INTEGER,
        target_func INTEGER, kind TEXT);
    CREATE TABLE vtables(addr INTEGER PRIMARY KEY, size INTEGER, name TEXT, demangled TEXT);
    CREATE TABLE vtable_slots(vtable INTEGER, idx INTEGER, value INTEGER, target_func INTEGER);
    CREATE TABLE padding(addr INTEGER, size INTEGER);
    CREATE TABLE gaps(addr INTEGER, size INTEGER);
    CREATE TABLE crt_regions(addr INTEGER, size INTEGER);
    """)
    con.execute("INSERT INTO meta VALUES('schema', ?)", (str(SCHEMA_VERSION),))
    con.execute("INSERT INTO meta VALUES('stats', ?)", (json.dumps(db["stats"]),))
    con.executemany(
        "INSERT INTO functions VALUES(?,?,?,?,?,?,?,?,?,?,?)",
        [
            (
                f["addr"],
                f["size"],
                f["section"],
                f["names"][0] if f["names"] else None,
                f["demangled"],
                f["category"],
                int(f["hookable"]),
                json.dumps(f["unhookable_reasons"]),
                json.dumps(sorted(set(f["flags"]))),
                json.dumps(f["sources"]),
                json.dumps(f["names"][1:]),
            )
            for f in db["funcs"]
        ],
    )
    con.executemany(
        "INSERT INTO symbols VALUES(?,?,?,?,?,?,?)",
        [
            (s["addr"], s["size"], s["name"], s["demangled"], s["type"], s["bind"], s["section"])
            for s in db["syms"]
        ],
    )
    con.executemany("INSERT INTO plt VALUES(?,?)", sorted(db["plt"].items()))
    con.executemany("INSERT INTO edges VALUES(?,?,?,?,?)", db["edges"])
    con.executemany("INSERT INTO vtables VALUES(?,?,?,?)", db["vtables"])
    con.executemany("INSERT INTO vtable_slots VALUES(?,?,?,?)", db["vslots"])
    con.executemany("INSERT INTO padding VALUES(?,?)", db["padding"])
    con.executemany("INSERT INTO gaps VALUES(?,?)", db["gaps"])
    con.executemany("INSERT INTO crt_regions VALUES(?,?)", db["crt_regions"])
    con.executescript("""
    CREATE INDEX symbols_addr ON symbols(addr);
    CREATE INDEX symbols_name ON symbols(name);
    CREATE INDEX edges_src ON edges(src_func);
    CREATE INDEX edges_dst ON edges(target_func);
    CREATE INDEX functions_cat ON functions(category);
    """)
    con.commit()
    con.close()


def main(argv=None) -> int:
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--out", default=str(wbre_config.ROOT / "build"))
    args = ap.parse_args(argv)
    cfg = wbre_config.load()
    binary = wbre_config.require_target(cfg)
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    doc, db = build(binary, cfg["target"]["client"]["sha256"])
    (out / "units.json").write_text(json.dumps(doc, indent=1, sort_keys=True) + "\n")
    write_db(out / "symbols.db", db)
    print(json.dumps(doc["stats"], indent=1))
    return 0


if __name__ == "__main__":
    sys.exit(main())

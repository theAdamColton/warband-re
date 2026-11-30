"""Unit I5: relocation-aware function comparator (the L3 check).

Compares one function in a match-build object file against the same function
in a linked target executable (by default the pinned game binary).

- Bytes must match exactly, except operands that carry a relocation in the .o.
- Every relocated operand is *resolved on both sides*: the target side's
  effective address must be the entity the .o relocation names. Masking
  without resolving is never done, so a call to the wrong function fails.
    named symbol      -> target address of that name (symtab/dynsym/PLT)
    own function/section -> same offset inside the target function
    .rodata / .data   -> referenced content compared (strings to NUL, merge
                         constants by entsize, otherwise up to the next anchor)
    static / .bss     -> can't be named in a stripped target: checked for
                         consistency (one .o entity <-> one target address),
                         reported as an assumption
- Output: a deterministic text diff (or --json) and exit code 0 = MATCH.

Usage:
  uv run tools/compare.py OBJ SYMBOL [--target EXE] [--addr 0x... --size N] [--json]
"""

from __future__ import annotations

import argparse
import json
import sys
from bisect import bisect_right
from dataclasses import dataclass, field
from pathlib import Path

from capstone import CS_ARCH_X86, CS_MODE_64, Cs
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from elftools.elf.sections import SymbolTableSection

import wbre_config
from elfimage import Image, plt_names

PC_RELATIVE = {"R_X86_64_PC32", "R_X86_64_PLT32"}
ABSOLUTE = {"R_X86_64_32": 4, "R_X86_64_32S": 4, "R_X86_64_64": 8}
SHF_WRITE, SHF_MERGE, SHF_STRINGS = 0x1, 0x10, 0x20
ANCHOR_CAP = 64  # max bytes compared for an unsized .rodata reference
CS = Cs(CS_ARCH_X86, CS_MODE_64)


# ---------------------------------------------------------------- target side
class Target:
    """A linked executable: bytes by address and name -> addresses."""

    def __init__(self, path: Path, units: Path | None = None):
        self.img = Image(path)
        self.by_name: dict[str, set[int]] = {}
        self._sizes: dict[str, set[int]] = {}
        for sec in self.img.section_list:
            if not isinstance(sec, SymbolTableSection):
                continue
            for s in sec.iter_symbols():
                if s.name and s["st_value"] and s["st_shndx"] != "SHN_UNDEF":
                    self.by_name.setdefault(s.name, set()).add(s["st_value"])
                    if s["st_size"]:
                        self._sizes.setdefault(s.name, set()).add(s["st_size"])
        for addr, name in plt_names(self.img).items():
            self.by_name.setdefault(name, set()).add(addr)
        self.func_starts: dict[int, int] = {}
        self._rev: dict[int, str] = {}
        self._rev_keys: list[int] = []
        if units is not None and units.exists():
            for u in json.loads(units.read_text())["functions"]:
                self.func_starts[int(u["addr"], 16)] = u["size"]

    def name_at(self, ea: int) -> str:
        """Best symbol for a target address: name, name+off, or bare address."""
        if not self._rev:
            for name, addrs in self.by_name.items():
                for a in addrs:
                    if a not in self._rev or len(name) < len(self._rev[a]):
                        self._rev[a] = name
            self._rev_keys = sorted(self._rev)
        if ea in self._rev:
            return self._rev[ea]
        i = bisect_right(self._rev_keys, ea) - 1
        if i >= 0 and ea - self._rev_keys[i] < 0x10000:
            base = self._rev_keys[i]
            return f"{self._rev[base]}+{ea - base:#x}"
        return f"{ea:#x}"

    def locate(self, name: str) -> tuple[int, int] | None:
        addrs = self.by_name.get(name)
        if not addrs or len(addrs) != 1:
            return None
        addr = next(iter(addrs))
        sizes = self._sizes.get(name, set())
        size = (next(iter(sizes)) if len(sizes) == 1 else None) or self.func_starts.get(addr)
        return (addr, size) if size else None


# ------------------------------------------------------------------- .o side
@dataclass
class ObjFunc:
    name: str
    section: str
    shndx: int
    offset: int
    code: bytes
    relocs: list[dict]  # offset (func-relative), type, sym, addend
    obj: ObjFile


class ObjFile:
    def __init__(self, path: Path):
        self.f = path.open("rb")
        self.elf = ELFFile(self.f)
        self.secs = list(self.elf.iter_sections())
        symtab = self.elf.get_section_by_name(".symtab")
        if not isinstance(symtab, SymbolTableSection):
            raise SystemExit(f"{path}: no .symtab")
        self.syms = list(symtab.iter_symbols())
        self.relocs: dict[int, list[dict]] = {}  # target shndx -> relocs
        for sec in self.secs:
            if isinstance(sec, RelocationSection):
                rows = []
                for r in sec.iter_relocations():
                    sym = self.syms[r["r_info_sym"]]
                    rows.append(
                        {
                            "offset": r["r_offset"],
                            "type": _rtype(r["r_info_type"]),
                            "sym": sym,
                            "addend": r["r_addend"],
                        }
                    )
                self.relocs[sec["sh_info"]] = sorted(rows, key=lambda x: x["offset"])

    def func(self, name: str) -> ObjFunc:
        for s in self.syms:
            if s.name == name and s["st_info"]["type"] == "STT_FUNC" and s["st_shndx"] != "SHN_UNDEF":
                shndx = s["st_shndx"]
                sec = self.secs[shndx]
                lo, hi = s["st_value"], s["st_value"] + s["st_size"]
                rel = [
                    dict(r, offset=r["offset"] - lo)
                    for r in self.relocs.get(shndx, [])
                    if lo <= r["offset"] < hi
                ]
                return ObjFunc(name, sec.name, shndx, lo, sec.data()[lo:hi], rel, self)
        raise SystemExit(f"symbol {name!r} not defined as a function in the object")

    def object_end(self, shndx: int, off: int) -> int | None:
        """End offset of the sized data symbol in shndx that contains off."""
        for s in self.syms:
            if (
                s["st_shndx"] == shndx
                and s["st_info"]["type"] == "STT_OBJECT"
                and s["st_size"]
                and s["st_value"] <= off < s["st_value"] + s["st_size"]
            ):
                return s["st_value"] + s["st_size"]
        return None

    def section_anchors(self, shndx: int) -> list[int]:
        """Every offset in section shndx that some relocation points at."""
        out = set()
        for rows in self.relocs.values():
            for r in rows:
                if r["sym"]["st_shndx"] == shndx:
                    out.add(r["sym"]["st_value"] + r["addend"] + _pc_bias(r))
        return sorted(out)


_RTYPES = {1: "R_X86_64_64", 2: "R_X86_64_PC32", 4: "R_X86_64_PLT32", 10: "R_X86_64_32", 11: "R_X86_64_32S"}


def _rtype(t: int) -> str:
    return _RTYPES.get(t, f"R_X86_64_#{t}")


def _pc_bias(r: dict) -> int:
    # A PC-relative addend folds in -(bytes from operand to insn end), usually
    # -4. Anchors only bound how far unsized data is compared, so the common
    # case is good enough here; compare() uses the exact decoded insn end.
    return 4 if r["type"] in PC_RELATIVE else 0


# ------------------------------------------------------------------ compare
@dataclass
class Result:
    symbol: str
    target_addr: int
    status: str = "MATCH"
    problems: list[str] = field(default_factory=list)
    assumptions: list[str] = field(default_factory=list)
    diff: list[str] = field(default_factory=list)

    def fail(self, msg: str) -> None:
        self.status = "MISMATCH"
        self.problems.append(msg)


def _insn_ends(code: bytes, base: int) -> list[tuple[int, int]]:
    return [(a - base, a - base + n) for a, n, _, _ in CS.disasm_lite(code, base)]


def _containing(insns: list[tuple[int, int]], starts: list[int], off: int) -> tuple[int, int] | None:
    i = bisect_right(starts, off) - 1
    return insns[i] if i >= 0 and off < insns[i][1] else None


def compare(fn: ObjFunc, tgt: Target, addr: int, size: int) -> Result:
    res = Result(fn.name, addr)
    orig = tgt.img.read(addr, size)
    if len(fn.code) != size:
        res.fail(f"size: ours {len(fn.code)} vs target {size}")
    insns = _insn_ends(fn.code, 0)
    starts = [a for a, _ in insns]
    seen_fwd: dict[tuple, int] = {}
    seen_rev: dict[int, tuple] = {}

    widths = {r["offset"]: 4 if r["type"] in PC_RELATIVE else ABSOLUTE.get(r["type"]) for r in fn.relocs}
    masked = {i for off, w in widths.items() if w for i in range(off, off + w)}
    differs = {
        i
        for i in range(max(len(fn.code), len(orig)))
        if i not in masked and fn.code[i : i + 1] != orig[i : i + 1]
    }
    unresolved = 0
    for r in fn.relocs:
        off, typ, sym, add = r["offset"], r["type"], r["sym"], r["addend"]
        width = widths[off]
        if width is None:
            res.fail(f"+{off:#x}: unsupported relocation {typ}")
            continue
        ins = _containing(insns, starts, off)
        if ins is None:
            res.fail(f"+{off:#x}: relocation not inside a decoded instruction")
            continue
        if off + width > len(orig) or differs.intersection(range(*ins)):
            unresolved += 1  # instruction itself differs: the byte diff explains it
            continue
        val = int.from_bytes(orig[off : off + width], "little", signed=typ != "R_X86_64_32")
        if typ in PC_RELATIVE:
            tail = ins[1] - off  # bytes from operand to insn end
            ea = addr + ins[1] + val  # effective address the CPU computes
            k = add + tail  # offset from the .o symbol to the referenced point
        else:
            ea, k = val, add
        _check_ref(res, fn, tgt, addr, off, sym, k, ea, seen_fwd, seen_rev)
    if unresolved:
        res.problems.append(f"{unresolved} relocation(s) not resolved: their instruction differs")

    _byte_diff(res, fn.code, orig, addr, masked)
    return res


def _check_ref(res, fn, tgt, addr, off, sym, k, ea, seen_fwd, seen_rev, where=None) -> None:
    where = where or f"+{off:#x}"
    stype, shndx = sym["st_info"]["type"], sym["st_shndx"]
    if stype == "STT_SECTION" or (sym["st_info"]["bind"] == "STB_LOCAL" and stype != "STT_FUNC"):
        osec = fn.obj.secs[shndx]
        o_off = sym["st_value"] + k
        if shndx == fn.shndx:  # label in our own function (jump target, jump table)
            want = addr + (o_off - fn.offset)
            if ea != want:
                res.fail(f"{where}: own-section ref {osec.name}+{o_off:#x}: target {ea:#x} != {want:#x}")
            return
        _check_content(res, fn, tgt, addr, where, shndx, osec, o_off, ea, seen_fwd, seen_rev)
        _consistent(res, where, (osec.name, o_off), ea, seen_fwd, seen_rev)
        return
    name = sym.name or f"<unnamed local #{sym['st_value']:#x}>"
    if name == fn.name:
        want = {addr + k}
    else:
        want = {a + k for a in tgt.by_name.get(name, ())}
    if want:
        if ea not in want:
            res.fail(f"{where}: ours {name}{k:+#x}, target {tgt.name_at(ea)} ({ea:#x})")
        return
    # Named in the .o but not in the target (stripped static): consistency only.
    if stype == "STT_FUNC" and tgt.func_starts and ea - k not in tgt.func_starts:
        res.fail(f"{where}: {name} (static) -> {ea:#x} is not a known function start")
        return
    res.assumptions.append(f"{where}: {name}{k:+#x} assumed at {ea:#x} (not named in target)")
    _consistent(res, where, (name, k), ea, seen_fwd, seen_rev)


def _consistent(res, where, key, ea, fwd, rev) -> None:
    if fwd.setdefault(key, ea) != ea:
        res.fail(f"{where}: {key[0]}+{key[1]:#x} maps to {ea:#x} here but {fwd[key]:#x} earlier")
    if rev.setdefault(ea, key) != key:
        res.fail(f"{where}: {ea:#x} is both {key[0]}+{key[1]:#x} and {rev[ea][0]}+{rev[ea][1]:#x}")


def _check_content(res, fn, tgt, addr, where, shndx, osec, o_off, ea, fwd, rev) -> None:
    flags = osec["sh_flags"]
    if osec["sh_type"] == "SHT_NOBITS":
        res.assumptions.append(f"{where}: {osec.name}+{o_off:#x} (bss) assumed at {ea:#x}")
        return
    data = osec.data()
    if not 0 <= o_off < len(data):
        res.fail(f"{where}: {osec.name}+{o_off:#x} outside section")
        return
    if flags & SHF_STRINGS:
        end = data.index(b"\0", o_off) + 1
    elif flags & SHF_MERGE and osec["sh_entsize"]:
        end = o_off + osec["sh_entsize"]
    else:
        # Bound, in order: a sized symbol covering the reference; a contiguous
        # run of relocated words starting here (jump table, vtable, pointer
        # array); else up to the next anchor, capped (and reported if capped).
        at = {r["offset"]: r for r in fn.obj.relocs.get(shndx, [])}
        run = o_off
        while run in at and at[run]["type"] in ABSOLUTE:
            run += ABSOLUTE[at[run]["type"]]
        obj_end = fn.obj.object_end(shndx, o_off)
        if obj_end is not None:
            end = obj_end
        elif run > o_off:
            end = min(run, len(data))
        else:
            anchors = [a for a in fn.obj.section_anchors(shndx) if a > o_off]
            end = min([len(data), o_off + ANCHOR_CAP, *anchors[:1]])
            if end == o_off + ANCHOR_CAP:
                res.assumptions.append(
                    f"{where}: unsized data at {osec.name}+{o_off:#x}: only {ANCHOR_CAP} bytes compared"
                )
    ours, theirs = data[o_off:end], tgt.img.read(ea, end - o_off)
    # Relocated words inside the referenced data are resolved like code
    # relocations: the target's stored pointer must be the named entity.
    inner = [r for r in fn.obj.relocs.get(shndx, []) if o_off <= r["offset"] < end]
    skip: set[int] = set()
    for r in inner:
        width = ABSOLUTE.get(r["type"])
        rel = r["offset"] - o_off
        if width is None:
            res.fail(f"{where}: unsupported {r['type']} inside {osec.name} data")
            continue
        skip.update(range(rel, rel + width))
        word = int.from_bytes(theirs[rel : rel + width], "little", signed=r["type"] == "R_X86_64_32S")
        _check_ref(
            res, fn, tgt, addr, rel, r["sym"], r["addend"], word, fwd, rev, where=f"{where} data+{rel:#x}"
        )
    bad = [i for i in range(len(ours)) if i not in skip and (i >= len(theirs) or ours[i] != theirs[i])]
    if bad:
        kind = "string" if flags & SHF_STRINGS else "data"
        res.fail(
            f"{where}: {kind} at {osec.name}+{o_off:#x} differs from target {ea:#x}: "
            f"ours {ours[:32]!r} vs {theirs[:32]!r}"
        )


def _byte_diff(res: Result, ours: bytes, orig: bytes, addr: int, masked: set[int]) -> None:
    n = max(len(ours), len(orig))
    bad = [
        i for i in range(n) if i not in masked and (i >= len(ours) or i >= len(orig) or ours[i] != orig[i])
    ]
    if not bad:
        return
    res.fail(f"{len(bad)} byte(s) differ outside relocations, first at +{bad[0]:#x}")
    theirs_at = {a - addr: (a - addr, n, m, o) for a, n, m, o in _lite(orig, addr)}
    ours_at = {a: (a, n, m, o) for a, n, m, o in _lite(ours, 0)}
    badset = set(bad)
    for off in sorted(set(theirs_at) | set(ours_at)):
        ta, ob = theirs_at.get(off), ours_at.get(off)
        span = range(off, off + max(ta[1] if ta else 0, ob[1] if ob else 0))
        mark = "!" if badset.intersection(span) else " "
        lt = f"{ta[2]} {ta[3]}" if ta else ""
        lo = f"{ob[2]} {ob[3]}" if ob else ""
        res.diff.append(f"{mark} +{off:04x}  {lt:<40} | {lo}")


def _lite(code: bytes, base: int):
    return list(CS.disasm_lite(code, base))


def render(res: Result) -> str:
    lines = [f"{res.status} {res.symbol} @ {res.target_addr:#x}"]
    lines += [f"  problem: {p}" for p in res.problems]
    lines += [f"  assumed: {a}" for a in res.assumptions]
    if res.diff:
        lines.append("  diff (target | ours):")
        lines += [f"  {d}" for d in res.diff]
    return "\n".join(lines)


# --------------------------------------------------------------------- main
def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("obj", type=Path)
    ap.add_argument("symbol", help="mangled function name in the object")
    ap.add_argument("--target", type=Path, help="linked executable (default: pinned game binary)")
    ap.add_argument("--units", type=Path, default=wbre_config.ROOT / "build" / "units.json")
    ap.add_argument("--addr", type=lambda s: int(s, 0), help="target address (default: by symbol name)")
    ap.add_argument("--size", type=int, help="target size (default: symbol size or units.json)")
    ap.add_argument("--json", action="store_true")
    a = ap.parse_args(argv)

    target = a.target or wbre_config.require_target(wbre_config.load())
    tgt = Target(target, a.units if a.target is None else None)
    fn = ObjFile(a.obj).func(a.symbol)
    if a.addr is not None:
        addr, size = a.addr, a.size or tgt.func_starts.get(a.addr)
    else:
        loc = tgt.locate(a.symbol)
        if loc is None:
            raise SystemExit(f"{a.symbol!r} not found in target; pass --addr/--size")
        addr, size = loc
    if not size:
        raise SystemExit(f"size unknown for {addr:#x}; pass --size")
    res = compare(fn, tgt, addr, size)
    if a.json:
        print(json.dumps(res.__dict__, indent=1))
    else:
        print(render(res))
    return 0 if res.status == "MATCH" else 1


if __name__ == "__main__":
    sys.exit(main())

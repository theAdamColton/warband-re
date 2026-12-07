"""Compact ground-truth function inspector and unmatched queue lister.

Replaces ad-hoc objdump/python/sqlite3/grep loops with one fast, token-lean view
that resolves calls, globals, .rodata strings, and float/double constants inline.

Usage:
  uv run tools/inspect_fn.py <query...> [--limit N] [--no-ghidra]
  uv run tools/inspect_fn.py --class rglWidget_base [--max-size 150] [--limit 10]
  uv run tools/inspect_fn.py --queue [--area rgl,d3d,tinyxml,nv_dds] [--max-size 150]
"""

from __future__ import annotations

import argparse
import json
import re
import sqlite3
import struct
import subprocess
import sys
import tempfile
from collections import defaultdict
from pathlib import Path

from capstone import CS_ARCH_X86, CS_MODE_64, Cs
from capstone.x86 import X86_OP_IMM, X86_OP_MEM, X86_REG_RIP

import compare
import wbre_config

CS = Cs(CS_ARCH_X86, CS_MODE_64)
CS.detail = True

HAVOK_RE = re.compile(r"(?:^|[^A-Za-z0-9_])hk[A-Za-z]|_ZN\d*hk")
FLOAT_OPS = {
    "movss",
    "addss",
    "subss",
    "mulss",
    "divss",
    "minss",
    "maxss",
    "sqrtss",
    "comiss",
    "ucomiss",
    "cvtss2sd",
    "cvtss2si",
    "cvttss2si",
    "xorps",
    "andps",
    "orps",
    "andnps",
    "movaps",
    "movups",
}
DOUBLE_OPS = {
    "movsd",
    "addsd",
    "subsd",
    "mulsd",
    "divsd",
    "minsd",
    "maxsd",
    "sqrtsd",
    "comisd",
    "ucomisd",
    "cvtsd2ss",
    "cvtsd2si",
    "cvttsd2si",
    "xorpd",
    "andpd",
    "orpd",
    "andnpd",
}


def class_of(demangled: str, symbol: str = "") -> str:
    s = (demangled or symbol).strip()
    # Find the parameter-list '(' at template depth 0
    depth = 0
    paren = len(s)
    for i, ch in enumerate(s):
        if ch == "<":
            depth += 1
        elif ch == ">" and depth > 0:
            depth -= 1
        elif ch == "(" and depth == 0:
            paren = i
            break
    head = s[:paren].strip()
    # Strip any return type before a top-level space (outside <...>, ignoring "operator ...")
    depth = 0
    last_sp = -1
    for i, ch in enumerate(head):
        if ch == "<":
            depth += 1
        elif ch == ">" and depth > 0:
            depth -= 1
        elif ch == " " and depth == 0:
            # Don't split on "operator ..."
            if head[:i].endswith("operator") or head[i + 1 :].startswith("const"):
                continue
            last_sp = i
    if last_sp != -1 and "::" in head[last_sp + 1 :]:
        head = head[last_sp + 1 :]
    # Find the last "::" at template depth 0
    depth = 0
    last_col = -1
    for i in range(len(head) - 1):
        ch = head[i]
        if ch == "<":
            depth += 1
        elif ch == ">" and depth > 0:
            depth -= 1
        elif depth == 0 and head[i : i + 2] == "::":
            last_col = i
    if last_col != -1:
        return head[:last_col]
    return "<free>"


def area_of(demangled: str, symbol: str = "") -> str:
    cls = class_of(demangled, symbol)
    if cls.startswith("TiXml") or "TiXml" in cls:
        return "tinyxml"
    if cls.startswith("nv_dds"):
        return "nv_dds"
    if cls.startswith(("CD3D", "CMyD3D", "D3D")) or "D3D" in cls:
        return "d3d"
    if cls.startswith("rgl") or (cls == "<free>" and (demangled or "").startswith("rgl")):
        return "rgl"
    return "game"


HAVOK_START = 0x10F2CC0  # libhk*.a begins right after nv_dds (0x10f2bf0)


def is_havok(u: dict) -> bool:
    if u.get("category") == "havok":
        return True
    if int(u["addr"], 16) >= HAVOK_START:
        return True
    dem = u.get("demangled") or ""
    sym = u.get("symbol") or ""
    return bool(HAVOK_RE.search(dem) or HAVOK_RE.search(sym))


def load_units() -> list[dict]:
    return json.loads((wbre_config.DATA / "units.json").read_text())["functions"]


def load_ghidra_index() -> dict[int, str]:
    idx = wbre_config.DATA / "ghidra" / "export" / "index.tsv"
    out: dict[int, str] = {}
    if not idx.exists():
        return out
    for line in idx.read_text(errors="replace").splitlines()[1:]:
        parts = line.split("\t")
        if len(parts) >= 4 and parts[3]:
            try:
                out[int(parts[0], 16)] = parts[3]
            except ValueError:
                pass
    return out


def load_gate_status(gate_json: Path | None = None) -> tuple[set[str], set[str]]:
    if gate_json is not None and gate_json.exists():
        d = json.loads(gate_json.read_text())
        return set(d.get("funcs", [])), set(d.get("wip", []))
    with tempfile.NamedTemporaryFile(suffix=".json", delete=False) as tf:
        tmp = Path(tf.name)
    try:
        subprocess.run(
            ["uv", "run", "-q", "tools/gate.py", "--json", str(tmp)],
            cwd=wbre_config.ROOT,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
            check=False,
        )
        if tmp.exists() and tmp.stat().st_size > 0:
            d = json.loads(tmp.read_text())
            return set(d.get("funcs", [])), set(d.get("wip", []))
        return set(), set()
    finally:
        tmp.unlink(missing_ok=True)


class Inspector:
    def __init__(self) -> None:
        units_path = wbre_config.DATA / "units.json"
        self.units = json.loads(units_path.read_text())["functions"]
        self.by_addr = {int(u["addr"], 16): u for u in self.units}
        self.by_sym = {u["symbol"]: u for u in self.units if u.get("symbol")}
        self.tgt = compare.Target(wbre_config.require_target(wbre_config.load()), units_path)
        # Prime reverse map
        self.tgt.name_at(0)
        self.ghidra = load_ghidra_index()
        self.db_path = wbre_config.DATA / "symbols.db"
        self.db = sqlite3.connect(f"file:{self.db_path}?mode=ro", uri=True) if self.db_path.exists() else None
        self.demangle_by_addr: dict[int, str] = {}
        if self.db is not None:
            for addr, dem, name in self.db.execute("SELECT addr, demangled, name FROM symbols"):
                if addr not in self.demangle_by_addr or (dem and len(dem) < len(self.demangle_by_addr[addr])):
                    self.demangle_by_addr[addr] = dem or name
            for addr, dem, sym in self.db.execute("SELECT addr, demangled, symbol FROM functions"):
                if dem or sym:
                    self.demangle_by_addr.setdefault(addr, dem or sym)
            for addr, name in self.db.execute("SELECT addr, name FROM plt"):
                self.demangle_by_addr[addr] = f"{name}@plt"

    def _describe_table(self, ea: int, mnemonic: str, scale: int) -> str | None:
        if ea in self.demangle_by_addr:
            return self.demangle_by_addr[ea]
        sec = self.tgt.img.section_of(ea)
        if sec is None:
            return None
        if sec.name.startswith(".rodata"):
            raw = self.tgt.img.read(ea, 64)
            if (mnemonic in DOUBLE_OPS or scale == 8) and len(raw) >= 8:
                if mnemonic in DOUBLE_OPS:
                    vals = [
                        round(struct.unpack_from("<d", raw, i)[0], 6) for i in range(0, min(len(raw), 32), 8)
                    ]
                    return f".rodata f64[0..{len(vals) - 1}]={vals}"
                vals = [hex(struct.unpack_from("<Q", raw, i)[0]) for i in range(0, min(len(raw), 32), 8)]
                return f".rodata u64[0..{len(vals) - 1}]=[{', '.join(vals)}]"
            if mnemonic in FLOAT_OPS and len(raw) >= 4:
                vals = [round(struct.unpack_from("<f", raw, i)[0], 6) for i in range(0, min(len(raw), 32), 4)]
                return f".rodata f32[0..{len(vals) - 1}]={vals}"
            if scale == 1 and len(raw) >= 4:
                vals = list(raw[:16])
                return f".rodata u8[0..{len(vals) - 1}]={vals}"
            if scale == 2 and len(raw) >= 4:
                vals = [struct.unpack_from("<h", raw, i)[0] for i in range(0, min(len(raw), 16), 2)]
                return f".rodata i16[0..{len(vals) - 1}]={vals}"
            if len(raw) >= 4:
                vals = [struct.unpack_from("<i", raw, i)[0] for i in range(0, min(len(raw), 32), 4)]
                return f".rodata i32[0..{len(vals) - 1}]={vals}"
        return self._describe_addr(ea, mnemonic)

    def _describe_addr(self, ea: int, mnemonic: str = "") -> str | None:
        if ea in self.demangle_by_addr:
            return self.demangle_by_addr[ea]
        if ea in self.by_addr:
            u = self.by_addr[ea]
            return f"unnamed_sub @ {ea:#x} ({u['size']}B, likely .part/.cold split)"
        sec = self.tgt.img.section_of(ea)
        if sec is not None and sec.name.startswith(".rodata"):
            raw = self.tgt.img.read(ea, 64)
            if mnemonic in FLOAT_OPS and len(raw) >= 4:
                val = struct.unpack("<f", raw[:4])[0]
                return f"float({val!r}) [0x{struct.unpack('<I', raw[:4])[0]:08x}]"
            if mnemonic in DOUBLE_OPS and len(raw) >= 8:
                val = struct.unpack("<d", raw[:8])[0]
                return f"double({val!r})"
            nul = raw.find(b"\x00")
            if nul > 0:
                s = raw[:nul]
                if all(32 <= b < 127 or b in (9, 10, 13) for b in s):
                    return json.dumps(s.decode("ascii"))
            if len(raw) >= 4:
                return f".rodata+{ea - sec['sh_addr']:#x} (u32=0x{struct.unpack('<I', raw[:4])[0]:08x})"
        name = self.tgt.name_at(ea)
        if not name.startswith("0x"):
            # Demangle base if possible
            base = name.split("+", 1)[0]
            if base in self.by_sym and self.by_sym[base].get("demangled"):
                suffix = name[len(base) :]
                return f"{self.by_sym[base]['demangled']}{suffix}"
            return name
        return None

    def disasm(self, addr: int, size: int) -> list[str]:
        code = self.tgt.img.read(addr, size)
        lines: list[str] = []
        end = addr + size
        for ins in CS.disasm(code, addr):
            off = ins.address - addr
            notes: list[str] = []
            for op in ins.operands:
                if op.type == X86_OP_IMM:
                    imm = op.imm & 0xFFFFFFFFFFFFFFFF
                    if ins.mnemonic.startswith(("call", "j")) and addr <= imm < end:
                        notes.append(f"+{imm - addr:03x}")
                    elif ins.mnemonic.startswith(("call", "j")) or imm >= 0x400000:
                        desc = self._describe_addr(imm, ins.mnemonic)
                        if desc:
                            notes.append(desc)
                elif op.type == X86_OP_MEM and op.mem.base == X86_REG_RIP:
                    ea = ins.address + ins.size + op.mem.disp
                    desc = self._describe_addr(ea, ins.mnemonic)
                    if desc:
                        notes.append(f"@{ea:#x} = {desc}")
                elif op.type == X86_OP_MEM and op.mem.base == 0 and op.mem.disp >= 0x400000:
                    ea = op.mem.disp & 0xFFFFFFFFFFFFFFFF
                    desc = self._describe_table(ea, ins.mnemonic, op.mem.scale)
                    if desc:
                        notes.append(f"@{ea:#x} = {desc}")
            cmt = f"  ; {' | '.join(notes)}" if notes else ""
            lines.append(f"  +{off:03x}  {ins.mnemonic:<7} {ins.op_str}{cmt}")
        return lines

    def unnamed_callees(self, addr: int, max_size: int = 120) -> list[dict]:
        """Direct unnamed function targets (typically GCC .part/.cold splits) small enough to inline."""
        if self.db is None:
            return []
        rows = self.db.execute(
            """SELECT DISTINCT e.target_func
               FROM edges e
               WHERE e.src_func = ? AND e.target_func IS NOT NULL AND e.target_func != ?
               ORDER BY e.target_func""",
            (addr, addr),
        ).fetchall()
        out = []
        for (tf,) in rows:
            u = self.by_addr.get(tf)
            if u and not u.get("symbol") and u.get("size", 9999) <= max_size and not is_havok(u):
                out.append(u)
        return out[:2]

    def callees(self, addr: int) -> list[str]:
        if self.db is None:
            return []
        rows = self.db.execute(
            """SELECT DISTINCT e.target, e.kind, f.demangled, f.symbol, p.name
               FROM edges e
               LEFT JOIN functions f ON f.addr = e.target_func
               LEFT JOIN plt p ON p.addr = e.target
               WHERE e.src_func = ?
               ORDER BY e.target""",
            (addr,),
        ).fetchall()
        out = []
        for target, kind, dem, sym, plt_name in rows:
            label = dem or sym or (f"{plt_name}@plt" if plt_name else f"{target:#x}")
            out.append(f"{kind} {label} ({target:#x})")
        return out[:12]

    def vtable_info(self, addr: int) -> list[str]:
        if self.db is None:
            return []
        rows = self.db.execute(
            """SELECT v.demangled, v.name, vs.idx
               FROM vtable_slots vs
               JOIN vtables v ON v.addr = vs.vtable
               WHERE vs.target_func = ?
               LIMIT 4""",
            (addr,),
        ).fetchall()
        return [f"{(d or n)}[slot {idx}]" for d, n, idx in rows]

    def render_vtable(self, cls: str, max_slots: int = 80) -> str | None:
        """Render a compact vtable slot listing for `cls` if present in symbols.db."""
        if self.db is None or not cls or cls == "<free>":
            return None
        row = self.db.execute(
            "SELECT addr, demangled, name FROM vtables WHERE demangled = ? LIMIT 1",
            (f"vtable for {cls}",),
        ).fetchone()
        if row is None:
            return None
        vt_addr, vt_dem, vt_name = row
        slots = self.db.execute(
            "SELECT idx, value, target_func FROM vtable_slots WHERE vtable = ? ORDER BY idx",
            (vt_addr,),
        ).fetchall()
        if not slots:
            return None
        lines = [f"=== {vt_dem or vt_name} @ {vt_addr:#x} ({len(slots)} entries; slot 2 == vtbl+0x00) ==="]
        shown = 0
        for idx, val, tf in slots:
            if idx < 2:
                continue
            if shown >= max_slots:
                lines.append(f"  ... ({len(slots) - 2 - shown} more slots)")
                break
            shown += 1
            off = (idx - 2) * 8
            if tf is not None and tf in self.by_addr:
                u = self.by_addr[tf]
                sym = u.get("symbol") or ""
                dem = u.get("demangled") or sym or f"sub_{tf:x}"
                dtor_tag = ""
                if sym.endswith("D0Ev"):
                    dtor_tag = " [D0]"
                elif sym.endswith("D1Ev"):
                    dtor_tag = " [D1]"
                elif sym.endswith("D2Ev"):
                    dtor_tag = " [D2]"
                bind = (u.get("binding") or "l")[0]
                lines.append(f"  slot {idx:2d} (+0x{off:03x}): {dem}{dtor_tag} ({u['size']}B, {bind})")
            elif val in self.demangle_by_addr:
                lines.append(f"  slot {idx:2d} (+0x{off:03x}): {self.demangle_by_addr[val]}")
            else:
                lines.append(f"  slot {idx:2d} (+0x{off:03x}): {val:#x}")
        return "\n".join(lines)

    def ghidra_code(self, addr: int, max_lines: int = 45) -> str | None:
        rel = self.ghidra.get(addr)
        if not rel:
            return None
        p = wbre_config.DATA / "ghidra" / "export" / rel
        if not p.exists():
            return None
        lines = p.read_text(errors="replace").splitlines()
        # Strip leading banner comments
        i = 0
        while i < len(lines) and (lines[i].startswith("//") or not lines[i].strip()):
            i += 1
        body = lines[i:]
        if len(body) > max_lines:
            body = [*body[:max_lines], f"// ... ({len(body) - max_lines} more lines)"]
        return "\n".join(body)

    def render_function(self, u: dict, *, show_ghidra: bool = True, max_ghidra_lines: int = 45) -> str:
        addr = int(u["addr"], 16)
        size = u["size"]
        bind = u.get("binding") or "local(static)"
        place = (
            "inline in header"
            if bind == "weak"
            else ("out-of-line in .cpp" if bind == "global" else "static in caller .cpp")
        )
        dem = u.get("demangled") or u.get("symbol") or f"sub_{addr:x}"
        sym = u.get("symbol") or "(unnamed)"
        parts = [
            f"=== {dem} ===",
            f"sym={sym}  addr={u['addr']}  size={size}B  binding={bind} ({place})",
        ]
        vt = self.vtable_info(addr)
        if vt:
            parts.append("vtable: " + ", ".join(vt))
        cal = self.callees(addr)
        if cal:
            parts.append("callees: " + "; ".join(cal))
        parts.append("disasm:")
        parts.extend(self.disasm(addr, size))
        for sub in self.unnamed_callees(addr):
            s_addr = int(sub["addr"], 16)
            parts.append(
                f"inlined unnamed callee @ {sub['addr']} ({sub['size']}B, likely .part/.cold split):"
            )
            parts.extend(self.disasm(s_addr, sub["size"]))
        if show_ghidra:
            gc = self.ghidra_code(addr, max_lines=max_ghidra_lines)
            if gc:
                parts.append("ghidra (reading aid only):")
                parts.append(gc)
        return "\n".join(parts)

    def find_matches(self, queries: list[str], *, max_size: int | None = None) -> list[dict]:
        found: list[dict] = []
        seen: set[int] = set()
        for q in queries:
            ql = q.lower()
            is_hex = bool(re.fullmatch(r"0x[0-9a-f]+", ql))
            target_addr = int(ql, 16) if is_hex else None
            for u in self.units:
                if u.get("category") != "game" or is_havok(u):
                    continue
                if max_size is not None and u["size"] > max_size:
                    continue
                addr = int(u["addr"], 16)
                if addr in seen:
                    continue
                sym = u.get("symbol") or ""
                dem = u.get("demangled") or ""
                if (
                    (target_addr is not None and addr == target_addr)
                    or sym == q
                    or ql in dem.lower()
                    or ql in sym.lower()
                ):
                    found.append(u)
                    seen.add(addr)
        found.sort(key=lambda u: (u["size"], int(u["addr"], 16)))
        return found


def pending_functions(
    units: list[dict],
    matched: set[str],
    wip: set[str],
    *,
    areas: set[str] | None = None,
    max_size: int = 300,
    min_size: int = 1,
    cls_filter: str | None = None,
) -> list[dict]:
    out = []
    for u in units:
        if u.get("category") != "game" or is_havok(u):
            continue
        sym = u.get("symbol")
        bind = u.get("binding")
        if not sym or bind not in ("global", "weak"):
            continue
        if sym in matched or sym in wip:
            continue
        sz = u["size"]
        if sz < min_size or sz > max_size:
            continue
        dem = u.get("demangled") or sym
        a = area_of(dem, sym)
        if areas and a not in areas:
            continue
        c = class_of(dem, sym)
        if cls_filter and c != cls_filter:
            continue
        out.append(u)
    out.sort(key=lambda u: (u["size"], int(u["addr"], 16)))
    return out


def find_ref_root() -> Path | None:
    for cand in (
        Path("/ref/mountandblade-decomp/src"),
        wbre_config.ROOT.parent / "mountandblade-decomp" / "src",
    ):
        if cand.is_dir():
            return cand
    return None


def search_ref(query: str, limit: int = 3, max_body_lines: int = 80) -> str:
    """Search M&B 1.011 reference decomp for a class/method/symbol and return compact snippets."""
    ref_src = find_ref_root()
    if ref_src is None:
        return "Reference decomp not available (/ref/mountandblade-decomp/src not found)."
    q_low = query.lower()
    # Also support "Class::method" -> match either full "Class::method" or "method(" in a file mentioning Class.
    parts = query.split("::", 1)
    cls_part = parts[0].lower() if len(parts) == 2 else ""
    fn_part = parts[1].lower() if len(parts) == 2 else q_low

    hits: list[tuple[int, Path, int, list[str]]] = []
    for p in sorted(ref_src.rglob("*")):
        if p.suffix not in (".cpp", ".h", ".hpp", ".c", ".inl"):
            continue
        try:
            txt = p.read_text(errors="replace")
        except OSError:
            continue
        txt_low = txt.lower()
        if fn_part not in txt_low:
            continue
        if cls_part and cls_part not in txt_low and cls_part not in p.stem.lower():
            continue
        lines = txt.splitlines()
        for idx, line in enumerate(lines):
            ll = line.lower()
            if q_low in ll:
                # Rank definitions (with '(' and not ending in ';') highest.
                is_def = "(" in line and not line.rstrip().endswith(";")
                rank = 0 if is_def else 2
                hits.append((rank, p, idx, lines))
            elif cls_part and f"{fn_part}(" in ll:
                is_def = not line.rstrip().endswith(";")
                rank = 1 if is_def else 3
                hits.append((rank, p, idx, lines))

    if not hits:
        return f"No matches for {query!r} in {ref_src}."

    # Deduplicate nearby hits in the same file.
    hits.sort(key=lambda x: (x[0], str(x[1]), x[2]))
    chosen: list[tuple[Path, int, list[str]]] = []
    for _rank, p, idx, lines in hits:
        if any(cp == p and abs(ci - idx) < 15 for cp, ci, _ in chosen):
            continue
        chosen.append((p, idx, lines))
        if len(chosen) >= limit:
            break

    blocks: list[str] = []
    for p, idx, lines in chosen:
        rel = p.relative_to(ref_src.parent)
        start = max(0, idx - 2)
        # Try to capture a brace-balanced function/struct body if '{' appears within 5 lines.
        end = min(len(lines), idx + 25)
        depth = 0
        opened = False
        for j in range(idx, min(len(lines), idx + max_body_lines)):
            for ch in lines[j]:
                if ch == "{":
                    depth += 1
                    opened = True
                elif ch == "}":
                    depth -= 1
            if opened and depth <= 0:
                end = j + 1
                break
            if not opened and j - idx > 5:
                break
        if opened and depth > 0:
            end = min(len(lines), idx + max_body_lines)
        snippet = "\n".join(f"  {k + 1:4d}: {lines[k]}" for k in range(start, end))
        if opened and depth > 0:
            snippet += "\n  ... (truncated)"
        blocks.append(f"=== REF {rel}:{idx + 1} ===\n{snippet}")
    return "\n\n".join(blocks)


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("queries", nargs="*", help="symbol, demangled substring, or 0xADDR")
    ap.add_argument("--class", dest="cls", help="exact class name (e.g. rglWidget_base)")
    ap.add_argument("--vtable", help="print vtable slot layout for exact class name")
    ap.add_argument("--ref", help="search M&B 1.011 reference decomp (e.g. rglMesh::compute_bounding_box)")
    ap.add_argument("--queue", action="store_true", help="list unmatched pending classes/functions")
    ap.add_argument("--area", help="comma-separated areas: rgl,d3d,tinyxml,nv_dds,game")
    ap.add_argument("--max-size", type=int, default=300)
    ap.add_argument("--min-size", type=int, default=1)
    ap.add_argument("--limit", type=int, default=12)
    ap.add_argument("--no-ghidra", action="store_true")
    ap.add_argument("--gate-json", type=Path, help="reuse existing gate.py --json output")
    ap.add_argument("--all", action="store_true", help="include already-matched functions when using --class")
    a = ap.parse_args(argv)

    if a.ref:
        print(search_ref(a.ref, limit=min(a.limit, 5)))
        return 0

    areas = {x.strip() for x in a.area.split(",") if x.strip()} if a.area else None

    if a.queue:
        matched, wip = load_gate_status(a.gate_json)
        units = load_units()
        pend = pending_functions(
            units, matched, wip, areas=areas, max_size=a.max_size, min_size=a.min_size, cls_filter=a.cls
        )
        by_cls: dict[tuple[str, str], list[dict]] = defaultdict(list)
        for u in pend:
            dem = u.get("demangled") or u["symbol"]
            by_cls[(area_of(dem, u["symbol"]), class_of(dem, u["symbol"]))].append(u)
        print(f"Pending unmatched <= {a.max_size}B: {len(pend)} functions across {len(by_cls)} classes")
        ranked = sorted(by_cls.items(), key=lambda kv: (-len(kv[1]), kv[1][0]["size"]))
        for (ar, cl), fns in ranked[: a.limit]:
            szs = [f["size"] for f in fns]
            g = sum(1 for f in fns if f.get("binding") == "global")
            w = sum(1 for f in fns if f.get("binding") == "weak")
            print(f"  {ar:<7} {cl:<38} n={len(fns):3d} (g={g:2d}, w={w:2d}) size={min(szs)}..{max(szs)}B")
        return 0

    insp = Inspector()
    if a.vtable:
        vt = insp.render_vtable(a.vtable)
        if not vt:
            print(f"No vtable found for {a.vtable}.")
            return 1
        print(vt)
        return 0
    if a.cls:
        matched, wip = (set(), set()) if a.all else load_gate_status(a.gate_json)
        funcs = pending_functions(
            insp.units,
            matched,
            wip,
            areas=areas,
            max_size=a.max_size,
            min_size=a.min_size,
            cls_filter=a.cls,
        )[: a.limit]
    elif a.queries:
        funcs = insp.find_matches(a.queries, max_size=a.max_size if a.max_size != 300 else None)[: a.limit]
    else:
        ap.print_help()
        return 2

    if not funcs:
        print("No matching functions found.")
        return 1

    for u in funcs:
        print(insp.render_function(u, show_ghidra=not a.no_ghidra))
        print()
    return 0


if __name__ == "__main__":
    sys.exit(main())

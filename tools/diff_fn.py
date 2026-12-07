#!/usr/bin/env python3
"""Fast single-symbol compile + sequence-aligned assembly diff.

Compiles one .cpp or header with exact config/build.toml flags and compares a
single symbol against the target binary — ignoring any WBRE_EQUIV / WBRE_WIP
markers and suppressing all other functions in the file.

Usage:
  uv run tools/diff_fn.py <file> <symbol_or_substr> [--context N] [--full] [--raw]
"""

from __future__ import annotations

import argparse
import difflib
import json
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

from elftools.elf.elffile import ELFFile
from elftools.elf.sections import SymbolTableSection

import build_wbre
import compare
import wbre_config

ROOT = wbre_config.ROOT
GXX = str(ROOT / "tools" / "bin" / "wbre-g++")
CPP = {".cpp", ".cc", ".cxx"}
HEADER_FLAGS = ["-x", "c++", "-fkeep-inline-functions"]

_HEX_RE = re.compile(r"\b0x[0-9a-fA-F]+\b")
_BRANCH_MNEMS = {
    "jmp",
    "je",
    "jne",
    "jz",
    "jnz",
    "jg",
    "jge",
    "jl",
    "jle",
    "ja",
    "jae",
    "jb",
    "jbe",
    "js",
    "jns",
    "jo",
    "jno",
    "jp",
    "jnp",
    "jcxz",
    "jecxz",
    "jrcxz",
}


def _bindings(obj: Path) -> dict[str, str]:
    with obj.open("rb") as f:
        symtab = ELFFile(f).get_section_by_name(".symtab")
        assert isinstance(symtab, SymbolTableSection)
        return {
            s.name: s["st_info"]["bind"].removeprefix("STB_").lower()
            for s in symtab.iter_symbols()
            if s["st_info"]["type"] == "STT_FUNC"
            and s["st_info"]["bind"] in ("STB_GLOBAL", "STB_WEAK")
            and s["st_shndx"] != "SHN_UNDEF"
        }


def _norm_insn(mnem: str, ops: str, addr: int, func_start: int, func_end: int) -> str:
    """Normalize an instruction for sequence alignment across byte-offset shifts."""
    if mnem in _BRANCH_MNEMS:
        # Normalize local branch target addresses so shifted jumps still align.
        return f"{mnem} <lbl>"
    if mnem == "call":
        return "call <fn>"
    # Normalize RIP-relative offsets ([rip + 0x...]) which shift whenever instruction offset shifts.
    norm_ops = re.sub(r"\[rip\s*[+-]\s*0x[0-9a-fA-F]+\]", "[rip+REL]", ops)
    return f"{mnem} {norm_ops}".strip()


def _annotate_target_insn(mnem: str, ops: str, addr: int, size: int, tgt: compare.Target) -> str:
    """Add compact inline call-target annotation for target disassembly."""
    if mnem == "call" and ops.startswith("0x"):
        try:
            ea = int(ops, 16)
            name = tgt.name_at(ea)
            if name and not name.startswith("0x"):
                return f"  ; {name}"
        except ValueError:
            pass
    return ""


def _aligned_diff(
    ours_bytes: bytes,
    orig_bytes: bytes,
    target_addr: int,
    tgt: compare.Target,
    context: int = 6,
    full: bool = False,
    max_lines: int = 120,
) -> list[str]:
    """Produce a sequence-aligned instruction diff (target | ours)."""
    t_insns = list(compare.CS.disasm_lite(orig_bytes, target_addr))
    o_insns = list(compare.CS.disasm_lite(ours_bytes, 0))
    t_end = target_addr + len(orig_bytes)
    o_end = len(ours_bytes)

    t_keys = [_norm_insn(m, o, a, target_addr, t_end) for a, _n, m, o in t_insns]
    o_keys = [_norm_insn(m, o, a, 0, o_end) for a, _n, m, o in o_insns]

    sm = difflib.SequenceMatcher(None, t_keys, o_keys, autojunk=False)
    rows: list[tuple[bool, str]] = []  # (is_diff, formatted_line)

    def fmt_t(idx: int) -> str:
        a, sz, m, o = t_insns[idx]
        off = a - target_addr
        ann = _annotate_target_insn(m, o, a, sz, tgt)
        txt = f"+{off:04x} {m} {o}".rstrip() + ann
        return txt

    def fmt_o(idx: int) -> str:
        a, _sz, m, o = o_insns[idx]
        return f"+{a:04x} {m} {o}".rstrip()

    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == "equal":
            for ti, oi in zip(range(i1, i2), range(j1, j2), strict=True):
                _ta, _tn, tm, to = t_insns[ti]
                _oa, _on, om, oo = o_insns[oi]
                # Even if normalized keys match, flag exact text mismatch (e.g. different reloc/imm).
                same_text = (tm == om and to == oo) or tm in _BRANCH_MNEMS or tm == "call" or "rip" in to
                mark = " " if same_text else "~"
                rows.append((not same_text, f"{mark} {fmt_t(ti):<46} | {fmt_o(oi)}"))
        elif tag == "replace":
            n = max(i2 - i1, j2 - j1)
            for k in range(n):
                lt = fmt_t(i1 + k) if i1 + k < i2 else ""
                lo = fmt_o(j1 + k) if j1 + k < j2 else ""
                rows.append((True, f"! {lt:<46} | {lo}"))
        elif tag == "delete":
            for ti in range(i1, i2):
                rows.append((True, f"- {fmt_t(ti):<46} |"))
        elif tag == "insert":
            for oi in range(j1, j2):
                rows.append((True, f"+ {'':<46} | {fmt_o(oi)}"))

    if full:
        out = [line for _, line in rows]
        return out

    # Keep only changed rows + `context` surrounding lines.
    keep = [False] * len(rows)
    for idx, (is_diff, _) in enumerate(rows):
        if is_diff:
            for k in range(max(0, idx - context), min(len(rows), idx + context + 1)):
                keep[k] = True

    out: list[str] = []
    skipped = 0
    for idx, (_is_diff, line) in enumerate(rows):
        if keep[idx]:
            if skipped:
                out.append(f"  ... ({skipped} matching insns omitted) ...")
                skipped = 0
            out.append(line)
        else:
            skipped += 1
    if skipped:
        out.append(f"  ... ({skipped} matching insns omitted) ...")

    if len(out) > max_lines:
        extra = len(out) - max_lines
        out = out[:max_lines] + [f"  ... ({extra} more diff lines; pass --full to see all) ..."]
    return out


def diff_symbol(
    src: Path,
    symbol_query: str,
    *,
    tgt: compare.Target | None = None,
    units: dict[int, dict] | None = None,
    context: int = 6,
    full: bool = False,
    raw: bool = False,
    max_lines: int = 120,
) -> tuple[int, str]:
    """Compile `src` and diff `symbol_query` against target. Returns (exit_code, report_text)."""
    src = src.resolve()
    if not src.is_file():
        return 2, f"error: file not found: {src}"

    cfg = build_wbre.load_build_config()
    flags = [*cfg["flags"]["src"], *build_wbre.tu_flags(cfg, src)]
    header = src.suffix not in CPP

    obj_dir = ROOT / "build" / "gate" / "obj"
    obj_dir.mkdir(parents=True, exist_ok=True)
    fd, obj_name = tempfile.mkstemp(prefix="wbre-diff-", suffix=".o", dir=obj_dir)
    os.close(fd)
    obj = Path(obj_name)
    try:
        cmd = [GXX, *flags, *(HEADER_FLAGS if header else []), "-c", str(src), "-o", str(obj)]
        r = subprocess.run(cmd, capture_output=True, text=True, check=False, cwd=ROOT)
        if r.returncode:
            return 2, f"compile failed ({src.relative_to(ROOT)}):\n{r.stderr.strip()}"

        defined = _bindings(obj)
        if symbol_query in defined:
            sym = symbol_query
        else:
            cands = sorted(s for s in defined if symbol_query in s)
            if not cands:
                return 2, (
                    f"symbol {symbol_query!r} not defined in {src.relative_to(ROOT)} "
                    f"({len(defined)} defined functions)"
                )
            if len(cands) > 1:
                listing = "\n  ".join(cands[:20])
                return 2, f"ambiguous symbol {symbol_query!r} ({len(cands)} matches):\n  {listing}"
            sym = cands[0]

        units_path = wbre_config.DATA / "units.json"
        if tgt is None:
            tgt = compare.Target(wbre_config.require_target(wbre_config.load()), units_path)
        if units is None:
            units = {int(u["addr"], 16): u for u in json.loads(units_path.read_text())["functions"]}

        loc = tgt.locate(sym)
        if loc is None:
            return 2, f"symbol {sym!r} not found in target binary"
        addr, size = loc
        u = units.get(addr)

        of = compare.ObjFile(obj)
        fn = of.func(sym)
        res = compare.compare(fn, tgt, addr, size)

        lines: list[str] = []
        our_bind = defined[sym]
        tgt_bind = u.get("binding") if u else ""
        if header and our_bind == "global":
            lines.append("BINDING WARNING: non-inline function in header (move to .cpp)")
        elif tgt_bind and our_bind != tgt_bind:
            lines.append(f"BINDING MISMATCH: ours={our_bind}, target={tgt_bind}")

        if res.status == "MATCH":
            flags_s = f"  [{' '.join(res.flags)}]" if res.flags else ""
            lines.append(f"MATCH {sym} @ {addr:#x} ({len(fn.code)}B){flags_s}")
            return 0, "\n".join(lines)

        delta = len(fn.code) - size
        lines.append(
            f"MISMATCH {sym} @ {addr:#x} (target {size}B vs ours {len(fn.code)}B, delta {delta:+d}B)"
        )
        for p in res.problems:
            lines.append(f"  problem: {p}")
        for a in res.assumptions:
            lines.append(f"  assumed: {a}")

        if raw:
            lines.append("  raw diff (target | ours):")
            lines.extend(f"  {d}" for d in res.diff)
        else:
            orig_bytes = tgt.img.read(addr, size)
            lines.append("  aligned diff (target | ours):")
            lines.extend(
                f"  {d}"
                for d in _aligned_diff(
                    fn.code,
                    orig_bytes,
                    addr,
                    tgt,
                    context=context,
                    full=full,
                    max_lines=max_lines,
                )
            )
        return 1, "\n".join(lines)
    finally:
        obj.unlink(missing_ok=True)


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("file", type=Path, help="source (.cpp) or header (.h/.hpp) file")
    ap.add_argument("symbol", help="mangled symbol name (or unique substring)")
    ap.add_argument("--context", type=int, default=6, help="context instructions around diffs (default: 6)")
    ap.add_argument(
        "--full", action="store_true", help="show all instructions without omitting matching runs"
    )
    ap.add_argument("--raw", action="store_true", help="show raw offset-aligned compare.py diff")
    a = ap.parse_args(argv)
    rc, text = diff_symbol(a.file, a.symbol, context=a.context, full=a.full, raw=a.raw)
    print(text)
    return rc


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
"""Slice Operation::run (0x102b050) by opcode via its jump table (0x1436ac0).

Usage:
  uv run tools/op_slice.py 30 31 32            # print annotated disasm + 1.011 ref for opcode(s)
  uv run tools/op_slice.py --list --todo       # list unimplemented opcodes (smallest first)
  uv run tools/op_slice.py --index             # write build/ops_index.json
"""

from __future__ import annotations

import argparse
import json
import os
import re
import sqlite3
import struct
from collections import defaultdict
from pathlib import Path

from capstone import CS_ARCH_X86, CS_MODE_64, Cs
from elftools.elf.elffile import ELFFile

import wbre_config

ROOT = wbre_config.ROOT
OP_RUN_ADDR = 0x102B050
OP_RUN_SIZE = 170570
JT_ADDR = 0x1436AC0
JT_MIN_OP = 30
JT_COUNT = 0xAB1 + 1  # 2738 entries: opcodes 30..2767
DEFAULT_ADDR = 0x104EB0D
EPILOGUE_ADDRS = {0x102B0C2, 0x102B430, 0x102B43A, 0x102B470, 0x102B480, 0x102B48C, 0x104EB0D}

SHARD_RANGES = [
    (30, 499, "ops_core"),
    (500, 699, "ops_slots"),
    (700, 899, "ops_math_pos"),
    (900, 1099, "ops_ui_scene"),
    (1100, 1399, "ops_party"),
    (1400, 1699, "ops_troop_item"),
    (1700, 1999, "ops_agent_mission"),
    (2000, 2399, "ops_str_game"),
    (2400, 2999, "ops_misc"),
]

_CASE_RE = re.compile(r"^[ \t]*case[ \t]+(0x[0-9a-fA-F]+|[0-9]+)[ \t]*:", re.MULTILINE)


def shard_for_opcode(op: int) -> str:
    for lo, hi, name in SHARD_RANGES:
        if lo <= op <= hi:
            return name
    return "ops_misc"


def implemented_opcodes(root: Path = ROOT) -> dict[int, str]:
    """Return {opcode: rel_inc_path} for all top-level `case <N>:` implemented in src/game/ops/*.inc."""
    ops_dir = root / "src" / "game" / "ops"
    found: dict[int, str] = {}
    if not ops_dir.is_dir():
        return found
    for inc in sorted(ops_dir.glob("*.inc")):
        rel = inc.relative_to(root).as_posix()
        depth = 0
        for line in inc.read_text(errors="replace").splitlines():
            code = line.split("//", 1)[0]
            if depth == 0:
                m = _CASE_RE.match(code)
                if m:
                    op = int(m.group(1), 0)
                    if op >= JT_MIN_OP:
                        found[op] = rel
            depth = max(0, depth + code.count("{") - code.count("}"))
    return found


def _load_elf_reader(exe: Path):
    f = exe.open("rb")
    elf = ELFFile(f)
    segs = [
        (s["p_vaddr"], s["p_vaddr"] + s["p_filesz"], s["p_offset"])
        for s in elf.iter_segments()
        if s["p_type"] == "PT_LOAD"
    ]

    def read_va(va: int, n: int) -> bytes:
        for s, e, off in segs:
            if s <= va < e:
                f.seek(off + (va - s))
                return f.read(min(n, e - va))
        return b""

    return f, read_va


def _load_sym_map() -> dict[int, str]:
    db = wbre_config.DATA / "symbols.db"
    if not db.exists():
        return {}
    con = sqlite3.connect(db)
    out: dict[int, str] = {}
    for addr, name, dem in con.execute("select addr, name, demangled from symbols"):
        out[addr] = dem or name
    con.close()
    return out


def parse_jump_table(exe: Path | None = None) -> list[dict]:
    exe = exe or wbre_config.require_target(wbre_config.load())
    f, read_va = _load_elf_reader(exe)
    try:
        entries = struct.unpack(f"<{JT_COUNT}Q", read_va(JT_ADDR, JT_COUNT * 8))
    finally:
        f.close()

    by_target: dict[int, list[int]] = defaultdict(list)
    for idx, tgt in enumerate(entries):
        if tgt != DEFAULT_ADDR:
            by_target[tgt].append(idx + JT_MIN_OP)

    sorted_tgts = sorted(by_target.keys())
    next_tgt = {
        tgt: (sorted_tgts[i + 1] if i + 1 < len(sorted_tgts) else DEFAULT_ADDR)
        for i, tgt in enumerate(sorted_tgts)
    }

    rows: list[dict] = []
    for idx, tgt in enumerate(entries):
        if tgt == DEFAULT_ADDR:
            continue
        op = idx + JT_MIN_OP
        est = min(next_tgt[tgt] - tgt, 2048)
        rows.append(
            {
                "opcode": op,
                "addr": f"{tgt:#x}",
                "end_addr": f"{next_tgt[tgt]:#x}",
                "est_size": est,
                "shard": shard_for_opcode(op),
                "shared_with": [o for o in by_target[tgt] if o != op],
            }
        )
    return rows


def _find_1011_case(opcode: int) -> str | None:
    for base in (
        Path(os.environ["WBRE_MB_DECOMP"]) if os.environ.get("WBRE_MB_DECOMP") else None,
        Path("/ref/mountandblade-decomp"),
        ROOT.parent / "mountandblade-decomp",
    ):
        if not base:
            continue
        p = base / "src" / "game" / "script" / "operation_execute.cpp"
        if not p.is_file():
            continue
        lines = p.read_text(errors="replace").splitlines()
        pat = re.compile(rf"^\s*case\s+(?:{opcode}|{opcode:#x})\b")
        for idx, line in enumerate(lines):
            if pat.match(line):
                out = [line]
                for j in range(idx + 1, min(len(lines), idx + 80)):
                    if re.match(r"^\s*(?:case\s+|default\s*:)", lines[j]) and j > idx + 1:
                        break
                    out.append(lines[j])
                return "\n".join(out)
    return None


def disassemble_case(op_row: dict, read_va, syms: dict[int, str], max_bytes: int = 1600) -> str:
    start = int(op_row["addr"], 16)
    end = int(op_row["end_addr"], 16)
    span = min(max(end - start, 64), max_bytes)
    code = read_va(start, span)
    md = Cs(CS_ARCH_X86, CS_MODE_64)
    lines: list[str] = []
    rip_re = re.compile(r"\[rip ([+-]) (0x[0-9a-f]+)\]")
    for ins in md.disasm(code, start):
        note = ""
        if ins.mnemonic in ("call", "jmp") and ins.op_str.startswith("0x"):
            tgt = int(ins.op_str, 16)
            if tgt in EPILOGUE_ADDRS:
                note = "  ; -> epilogue"
            elif tgt in syms:
                note = f"  ; {syms[tgt]}"
        m = rip_re.search(ins.op_str)
        if m:
            sign = 1 if m.group(1) == "+" else -1
            va = ins.address + ins.size + sign * int(m.group(2), 16)
            if va in syms:
                note = f"  ; @{va:#x} = {syms[va]}"
            else:
                note = f"  ; @{va:#x}"
        lines.append(f"  +{ins.address - start:03x}  {ins.address:#x}  {ins.mnemonic:<8s} {ins.op_str}{note}")
        if ins.mnemonic == "jmp" and ins.op_str.startswith("0x"):
            tgt = int(ins.op_str, 16)
            if tgt in EPILOGUE_ADDRS and ins.address - start >= (end - start) - 16:
                break
    return "\n".join(lines)


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("opcodes", nargs="*", help="opcode number(s) (decimal or 0x hex)")
    ap.add_argument("--index", action="store_true", help="write build/ops_index.json")
    ap.add_argument("--list", action="store_true", help="list opcodes")
    ap.add_argument("--todo", action="store_true", help="with --list: only unimplemented opcodes")
    ap.add_argument("--shard", help="with --list: filter by shard name")
    ap.add_argument("--max-size", type=int, default=0, help="with --list: max est_size in bytes")
    ap.add_argument("--limit", type=int, default=40, help="with --list: max rows to print")
    a = ap.parse_args(argv)

    rows = parse_jump_table()
    if a.index:
        out = ROOT / "build" / "ops_index.json"
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text(json.dumps({"opcodes": rows}, indent=1) + "\n")
        by_shard: dict[str, int] = defaultdict(int)
        for r in rows:
            by_shard[r["shard"]] += 1
        print(f"wrote {len(rows)} opcodes to {out}")
        for k, v in sorted(by_shard.items()):
            print(f"  {k:20s} {v:4d} opcodes")
        return 0

    impl = implemented_opcodes()
    if a.list:
        filtered = rows
        if a.todo:
            filtered = [r for r in filtered if r["opcode"] not in impl]
        if a.shard:
            filtered = [r for r in filtered if r["shard"] == a.shard]
        if a.max_size:
            filtered = [r for r in filtered if r["est_size"] <= a.max_size]
        filtered.sort(key=lambda r: (r["est_size"], r["opcode"]))
        for r in filtered[: a.limit]:
            st = "IMPL" if r["opcode"] in impl else "todo"
            print(
                f"  op {r['opcode']:4d} (0x{r['opcode']:03x})  {r['est_size']:4d}B  [{st}]  "
                f"{r['shard']:18s}  @ {r['addr']}"
            )
        print(f"showing {min(len(filtered), a.limit)}/{len(filtered)} (implemented: {len(impl)}/{len(rows)})")
        return 0

    if not a.opcodes:
        ap.print_help()
        return 2

    by_op = {r["opcode"]: r for r in rows}
    exe = wbre_config.require_target(wbre_config.load())
    f, read_va = _load_elf_reader(exe)
    syms = _load_sym_map()
    try:
        for tok in a.opcodes:
            op = int(tok, 0)
            row = by_op.get(op)
            if not row:
                print(f"opcode {op} ({op:#x}): not in Operation::run jump table (default/block op)")
                continue
            st = f"implemented in {impl[op]}" if op in impl else f"todo -> src/game/ops/{row['shard']}.inc"
            print(f"=== Operation::run opcode {op} ({op:#x}) | {row['est_size']}B | {st} ===")
            print(
                "prologue context: r14=this (Operation*), r15=local_variables (long long*), "
                "r12=context (const int&), [rbp-0x108c0]=error (int&)"
            )
            print("                  [rbp-0x107e0+i*8]=vals[i], [rbp-0x10820+i*4]=param_types[i]")
            if row["shared_with"]:
                print(f"shared target with opcodes: {row['shared_with']}")
            print("disasm:")
            print(disassemble_case(row, read_va, syms))
            ref = _find_1011_case(op)
            if ref:
                print("1.011 ref (operation_execute.cpp):")
                print(ref)
            print()
    finally:
        f.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
"""Exact GCC 5.4.0 struct/class layout and byte-offset lookup tool.

Compiles a tiny stub with wbre-g++ -g and parses DWARF so agents can map
disassembly offsets (e.g. [rdi + 0x141b8]) directly to C++ field names, types,
sizes, and header line numbers in one command.

Usage:
  uv run tools/struct_layout.py <TypeName> [0xoffset ...] [--header path/to/file.h]
"""

from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Any

from elftools.elf.elffile import ELFFile

import build_wbre
import wbre_config

ROOT = wbre_config.ROOT
GXX = str(ROOT / "tools" / "bin" / "wbre-g++")


def find_header_for_type(type_name: str) -> Path | None:
    """Find the header defining `struct/class <type_name>` (non-forward declaration)."""
    # Strip namespace/template args if any for the regex search.
    base_name = type_name.split("::")[-1].split("<")[0].strip()
    pat = re.compile(
        rf"^\s*(?:struct|class)\s+(?:alignas\([^)]*\)\s+)?{re.escape(base_name)}\b(?:\s*:[^{{;]+)?\s*\{{",
        re.MULTILINE,
    )
    # Also match `struct Foo\n{`
    pat_nl = re.compile(
        rf"^\s*(?:struct|class)\s+{re.escape(base_name)}\b[^\n;]*\n\s*\{{",
        re.MULTILINE,
    )
    candidates: list[Path] = []
    for root_dir in (ROOT / "include", ROOT / "src"):
        if not root_dir.is_dir():
            continue
        for p in sorted(root_dir.rglob("*.h")):
            try:
                txt = p.read_text(errors="replace")
            except OSError:
                continue
            if base_name not in txt:
                continue
            if pat.search(txt) or pat_nl.search(txt):
                candidates.append(p)
    if not candidates:
        return None
    # Prefer exact filename match (e.g. Game -> include/game.h, rglMesh -> src/rgl/rgl_mesh.h)
    norm = base_name.lower().replace("_", "")
    candidates.sort(
        key=lambda p: (
            0 if p.stem.lower().replace("_", "") == norm else 1,
            0 if "include" in p.parts else 1,
            len(str(p)),
        )
    )
    return candidates[0]


def _die_name(die) -> str:
    attr = die.attributes.get("DW_AT_name")
    if attr is None:
        return ""
    v = attr.value
    return v.decode("utf-8", errors="replace") if isinstance(v, bytes) else str(v)


def _die_by_offset(cu, rel_or_abs_attr) -> Any:
    """Resolve a DW_AT_type reference within a CU."""
    if rel_or_abs_attr is None:
        return None
    form = rel_or_abs_attr.form
    if form in ("DW_FORM_ref1", "DW_FORM_ref2", "DW_FORM_ref4", "DW_FORM_ref8", "DW_FORM_ref_udata"):
        target = cu.cu_offset + rel_or_abs_attr.value
    elif form == "DW_FORM_ref_addr":
        target = rel_or_abs_attr.value
    else:
        return None
    return cu.get_DIE_from_refaddr(target)


def _member_offset(die) -> int | None:
    attr = die.attributes.get("DW_AT_data_member_location")
    if attr is None:
        return None
    v = attr.value
    if isinstance(v, int):
        return v
    # DWARF expression (e.g. DW_OP_plus_uconst)
    if isinstance(v, list) and len(v) >= 2 and v[0] == 0x23:
        # LEB128 uconst
        res = 0
        shift = 0
        for b in v[1:]:
            res |= (b & 0x7F) << shift
            if not (b & 0x80):
                break
            shift += 7
        return res
    return None


def _type_size(cu, die, seen: set[int] | None = None) -> int | None:
    if die is None:
        return None
    if seen is None:
        seen = set()
    if die.offset in seen:
        return None
    seen.add(die.offset)
    if "DW_AT_byte_size" in die.attributes:
        return int(die.attributes["DW_AT_byte_size"].value)
    tag = die.tag
    if tag in ("DW_TAG_typedef", "DW_TAG_const_type", "DW_TAG_volatile_type", "DW_TAG_restrict_type"):
        return _type_size(cu, _die_by_offset(cu, die.attributes.get("DW_AT_type")), seen)
    if tag == "DW_TAG_pointer_type" or tag == "DW_TAG_reference_type":
        return 8
    if tag == "DW_TAG_array_type":
        elem = _type_size(cu, _die_by_offset(cu, die.attributes.get("DW_AT_type")), seen)
        if elem is None:
            return None
        total = elem
        for ch in die.iter_children():
            if ch.tag == "DW_TAG_subrange_type":
                if "DW_AT_upper_bound" in ch.attributes:
                    ub = ch.attributes["DW_AT_upper_bound"].value
                    if isinstance(ub, int):
                        total *= ub + 1
                elif "DW_AT_count" in ch.attributes:
                    cnt = ch.attributes["DW_AT_count"].value
                    if isinstance(cnt, int):
                        total *= cnt
                else:
                    return 0
        return total
    return None


def _type_str(cu, die, depth: int = 0) -> str:
    if die is None or depth > 8:
        return "void"
    tag = die.tag
    name = _die_name(die)
    if tag == "DW_TAG_base_type":
        return name or "base"
    if tag in ("DW_TAG_structure_type", "DW_TAG_class_type", "DW_TAG_union_type", "DW_TAG_enumeration_type"):
        return name or f"<anon {tag.removeprefix('DW_TAG_').removesuffix('_type')}>"
    if tag == "DW_TAG_typedef":
        return name or _type_str(cu, _die_by_offset(cu, die.attributes.get("DW_AT_type")), depth + 1)
    if tag == "DW_TAG_pointer_type":
        return f"{_type_str(cu, _die_by_offset(cu, die.attributes.get('DW_AT_type')), depth + 1)} *"
    if tag == "DW_TAG_reference_type":
        return f"{_type_str(cu, _die_by_offset(cu, die.attributes.get('DW_AT_type')), depth + 1)} &"
    if tag == "DW_TAG_const_type":
        return f"const {_type_str(cu, _die_by_offset(cu, die.attributes.get('DW_AT_type')), depth + 1)}"
    if tag == "DW_TAG_volatile_type":
        return f"volatile {_type_str(cu, _die_by_offset(cu, die.attributes.get('DW_AT_type')), depth + 1)}"
    if tag == "DW_TAG_array_type":
        elem = _type_str(cu, _die_by_offset(cu, die.attributes.get("DW_AT_type")), depth + 1)
        dims = []
        for ch in die.iter_children():
            if ch.tag == "DW_TAG_subrange_type":
                if "DW_AT_upper_bound" in ch.attributes and isinstance(
                    ch.attributes["DW_AT_upper_bound"].value, int
                ):
                    dims.append(f"[{ch.attributes['DW_AT_upper_bound'].value + 1}]")
                elif "DW_AT_count" in ch.attributes and isinstance(ch.attributes["DW_AT_count"].value, int):
                    dims.append(f"[{ch.attributes['DW_AT_count'].value}]")
                else:
                    dims.append("[]")
        return f"{elem}{''.join(dims)}"
    if tag == "DW_TAG_subroutine_type":
        return "fn(...)"
    return name or tag.removeprefix("DW_TAG_")


def _unwrap_type(cu, die):
    """Strip typedef/const/volatile wrappers to inspect underlying struct/array."""
    seen: set[int] = set()
    while die is not None and die.offset not in seen:
        seen.add(die.offset)
        if die.tag in ("DW_TAG_typedef", "DW_TAG_const_type", "DW_TAG_volatile_type"):
            die = _die_by_offset(cu, die.attributes.get("DW_AT_type"))
        else:
            break
    return die


def _decl_loc(cu, lineprog, die) -> str:
    if lineprog is None:
        return ""
    f_attr = die.attributes.get("DW_AT_decl_file")
    l_attr = die.attributes.get("DW_AT_decl_line")
    if f_attr is None or l_attr is None:
        return ""
    f_idx = int(f_attr.value)
    line = int(l_attr.value)
    entries = lineprog["file_entry"]
    if f_idx <= 0 or f_idx > len(entries):
        return ""
    fe = entries[f_idx - 1]
    fname = fe.name.decode("utf-8", errors="replace")
    d_idx = fe.dir_index
    if d_idx > 0 and d_idx <= len(lineprog["include_directory"]):
        dname = lineprog["include_directory"][d_idx - 1].decode("utf-8", errors="replace")
        full = Path(dname) / fname
    else:
        full = Path(fname)
    try:
        rel = full.resolve().relative_to(ROOT)
    except ValueError:
        rel = full
    return f"{rel}:{line}"


def _collect_fields(cu, lineprog, struct_die, base_off: int = 0, prefix: str = "") -> list[dict]:
    """Collect flattened fields (including inherited base class fields) for a struct/class DIE."""
    fields: list[dict] = []
    for ch in struct_die.iter_children():
        if ch.tag == "DW_TAG_inheritance":
            mo = _member_offset(ch)
            btype = _unwrap_type(cu, _die_by_offset(cu, ch.attributes.get("DW_AT_type")))
            if mo is not None and btype is not None:
                bname = _die_name(btype)
                fields.extend(_collect_fields(cu, lineprog, btype, base_off + mo, f"{prefix}{bname}::"))
        elif ch.tag == "DW_TAG_member":
            mo = _member_offset(ch)
            if mo is None:
                continue  # static data member
            tdie = _die_by_offset(cu, ch.attributes.get("DW_AT_type"))
            name = _die_name(ch) or "<anon>"
            sz = _type_size(cu, tdie) or 0
            fields.append(
                {
                    "offset": base_off + mo,
                    "size": sz,
                    "name": f"{prefix}{name}",
                    "type": _type_str(cu, tdie),
                    "type_die": _unwrap_type(cu, tdie),
                    "loc": _decl_loc(cu, lineprog, ch),
                }
            )
    fields.sort(key=lambda f: (f["offset"], f["size"]))
    return fields


def _drill_offset(cu, lineprog, f: dict, target_off: int, depth: int = 0) -> str:
    """If `target_off` lands inside a nested struct or array field, describe the inner path."""
    rel = target_off - f["offset"]
    if depth >= 4:
        return f"+{rel:#x}" if rel else ""
    tdie = f["type_die"]
    if tdie is None:
        return f"+{rel:#x}" if rel else ""
    if tdie.tag == "DW_TAG_array_type":
        elem_die = _unwrap_type(cu, _die_by_offset(cu, tdie.attributes.get("DW_AT_type")))
        elem_sz = _type_size(cu, elem_die)
        if elem_sz and elem_sz > 0:
            idx = rel // elem_sz
            rem = rel % elem_sz
            if rem == 0:
                return f"[{idx}]"
            if elem_die is not None and elem_die.tag in ("DW_TAG_structure_type", "DW_TAG_class_type"):
                sub = _find_at_offset(cu, lineprog, elem_die, rem, depth + 1)
                if sub:
                    return f"[{idx}].{sub}"
            return f"[{idx}]+{rem:#x}"
    if tdie.tag in ("DW_TAG_structure_type", "DW_TAG_class_type", "DW_TAG_union_type") and rel >= 0:
        sub = _find_at_offset(cu, lineprog, tdie, rel, depth + 1)
        if sub:
            return f".{sub}"
    return f"+{rel:#x}" if rel else ""


def _find_at_offset(cu, lineprog, struct_die, rel_off: int, depth: int) -> str | None:
    sub_fields = _collect_fields(cu, lineprog, struct_die)
    for sf in sub_fields:
        if sf["offset"] <= rel_off < sf["offset"] + max(1, sf["size"]):
            tail = _drill_offset(cu, lineprog, sf, rel_off, depth)
            return f"{sf['name']}{tail} ({sf['type']})"
    return None


def inspect_layout(
    type_name: str,
    offsets: list[int],
    header: Path | None = None,
    hide_pad: bool = False,
) -> tuple[int, str]:
    if header is None:
        header = find_header_for_type(type_name)
        if header is None:
            return 2, f"error: could not find header defining `{type_name}`; pass --header <path>"
    else:
        header = header.resolve()
        if not header.is_file():
            return 2, f"error: header not found: {header}"

    cfg = build_wbre.load_build_config()
    # Keep include & dialect flags, drop -O2 so DWARF is fast and clean.
    flags = [f for f in cfg["flags"]["src"] if not f.startswith("-O")]
    flags.extend(f for f in build_wbre.tu_flags(cfg, header) if not f.startswith("-O"))

    obj_dir = ROOT / "build" / "gate" / "obj"
    obj_dir.mkdir(parents=True, exist_ok=True)
    fd_cpp, cpp_name = tempfile.mkstemp(prefix="wbre-layout-", suffix=".cpp", dir=obj_dir)
    fd_o, obj_name = tempfile.mkstemp(prefix="wbre-layout-", suffix=".o", dir=obj_dir)
    os.close(fd_cpp)
    os.close(fd_o)
    cpp_path = Path(cpp_name)
    obj_path = Path(obj_name)
    try:
        cpp_path.write_text(
            f'#include "{header}"\n'
            f"typedef {type_name} _wbre_layout_t;\n"
            f"extern _wbre_layout_t *_wbre_layout_probe;\n"
            f"unsigned long _wbre_layout_sz = sizeof(_wbre_layout_t);\n"
            f"_wbre_layout_t *_wbre_layout_probe = 0;\n"
        )
        cmd = [
            GXX,
            *flags,
            "-g",
            "-O0",
            "-femit-class-debug-always",
            "-c",
            str(cpp_path),
            "-o",
            str(obj_path),
        ]
        r = subprocess.run(cmd, capture_output=True, text=True, check=False, cwd=ROOT)
        if r.returncode:
            return 2, f"compile failed for {type_name} ({header.relative_to(ROOT)}):\n{r.stderr.strip()}"

        with obj_path.open("rb") as fh:
            elf = ELFFile(fh)
            if not elf.has_dwarf_info():
                return 2, "error: no DWARF info in compiled probe object"
            dwarf = elf.get_dwarf_info()
            cu = next(dwarf.iter_CUs())
            lineprog = dwarf.line_program_for_CU(cu)

            # Find _wbre_layout_probe variable -> pointer -> target struct DIE.
            target_die = None
            for die in cu.iter_DIEs():
                if die.tag == "DW_TAG_variable" and _die_name(die) == "_wbre_layout_probe":
                    ptr_die = _unwrap_type(cu, _die_by_offset(cu, die.attributes.get("DW_AT_type")))
                    if ptr_die is not None and ptr_die.tag == "DW_TAG_pointer_type":
                        target_die = _unwrap_type(
                            cu, _die_by_offset(cu, ptr_die.attributes.get("DW_AT_type"))
                        )
                    break

            if target_die is None:
                return 2, f"error: DWARF DIE for `{type_name}` not found"

            sz = _type_size(cu, target_die) or 0
            loc = _decl_loc(cu, lineprog, target_die)
            fields = _collect_fields(cu, lineprog, target_die)

            out: list[str] = [f"{type_name} (sizeof = {sz:#x} / {sz}B, {loc})"]
            if offsets:
                for off in offsets:
                    hit = None
                    for f in fields:
                        if f["offset"] <= off < f["offset"] + max(1, f["size"]):
                            hit = f
                            break
                    if hit is None:
                        if off >= sz:
                            out.append(f"  {off:#06x} -> OUT OF BOUNDS (sizeof = {sz:#x})")
                        else:
                            out.append(f"  {off:#06x} -> <alignment padding / gap>")
                    else:
                        tail = _drill_offset(cu, lineprog, hit, off)
                        exact = "" if off == hit["offset"] else f" (field @{hit['offset']:#x}{tail})"
                        loc_s = f"  [{hit['loc']}]" if hit["loc"] else ""
                        out.append(
                            f"  {off:#06x} -> {hit['type']} {hit['name']}{exact} (size {hit['size']:#x}){loc_s}"
                        )
            else:
                for f in fields:
                    if hide_pad and ("pad_" in f["name"] or "unk_" in f["name"]):
                        continue
                    loc_s = f"  [{f['loc']}]" if f["loc"] else ""
                    out.append(f"  +{f['offset']:05x}  ({f['size']:4d}B)  {f['type']:<28} {f['name']}{loc_s}")
            return 0, "\n".join(out)
    finally:
        cpp_path.unlink(missing_ok=True)
        obj_path.unlink(missing_ok=True)


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("type_name", help="C++ struct or class name (e.g. Game, rglMesh, Party)")
    ap.add_argument("offsets", nargs="*", help="hex or decimal byte offsets to look up (e.g. 0x850 0x141b8)")
    ap.add_argument("--header", type=Path, help="explicit header path (auto-detected if omitted)")
    ap.add_argument("--no-pad", action="store_true", help="omit pad_*/unk_* fields when dumping full layout")
    a = ap.parse_args(argv)
    try:
        offs = [int(x, 0) for x in a.offsets]
    except ValueError as e:
        print(f"error: invalid offset: {e}", file=sys.stderr)
        return 2
    rc, text = inspect_layout(a.type_name, offs, header=a.header, hide_pad=a.no_pad)
    print(text)
    return rc


if __name__ == "__main__":
    sys.exit(main())

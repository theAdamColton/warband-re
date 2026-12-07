"""Unit I7: build libwbre.so = hook loader + reconstructed src + hook table.

- src/**/*.cpp     compiled with -fPIC + [flags].src + [tu_flags] + [warnings].src
- hook/*.cpp       compiled with [flags].hook + [warnings].hook (-Werror)
- hooks_table.cpp  generated: one entry per global function defined in src/
                   that the target names (addr/size from its symbols; must be
                   hookable per units.json when that is given)
- link with hook/wbre.map (nothing exported) -> OUT/libwbre.so
- OUT/compile_commands.json for clang-tidy

Usage:
  uv run tools/build_wbre.py                       # game target, src/ -> build/wbre
  uv run tools/build_wbre.py --src DIR --target EXE --units none --out DIR
  uv run tools/build_wbre.py --src none            # empty table (loader only)
"""

from __future__ import annotations

import argparse
import fnmatch
import json
import os
import shlex
import subprocess
import sys
import tomllib
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from pathlib import Path

from elftools.common.exceptions import ELFError
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from elftools.elf.sections import SymbolTableSection

import compare
import equiv
import lint_src
import wbre_config

ROOT = wbre_config.ROOT
GXX = ROOT / "tools" / "bin" / "wbre-g++"


def _parse_depfile(dep: Path) -> list[Path] | None:
    try:
        text = dep.read_text(errors="replace").replace("\\\n", " ")
    except OSError:
        return None
    colon = text.find(":")
    if colon < 0:
        return None
    deps: list[Path] = []
    cur: list[str] = []
    rest = text[colon + 1 :]
    i = 0
    while i < len(rest):
        ch = rest[i]
        if ch == "\\" and i + 1 < len(rest) and rest[i + 1] == " ":
            cur.append(" ")
            i += 2
            continue
        if ch.isspace():
            if cur:
                deps.append(Path("".join(cur)))
                cur.clear()
        else:
            cur.append(ch)
        i += 1
    if cur:
        deps.append(Path("".join(cur)))
    return deps


def _obj_is_fresh(src: Path, obj: Path, flags: list[str], dep: Path, meta: Path) -> bool:
    if not (obj.exists() and dep.exists() and meta.exists()):
        return False
    expected_meta = "\0".join([str(src), *flags])
    try:
        if meta.read_text() != expected_meta:
            return False
        obj_mtime = obj.stat().st_mtime
        if src.stat().st_mtime > obj_mtime:
            return False
    except OSError:
        return False
    deps = _parse_depfile(dep)
    if deps is None:
        return False
    for d in deps:
        try:
            if d.stat().st_mtime > obj_mtime:
                return False
        except OSError:
            return False
    return True


def _compile_unit(
    src: Path,
    obj: Path,
    flags: list[str],
    *,
    strip_init_array: bool = False,
    clean: bool = False,
) -> bool:
    dep = obj.with_suffix(".d")
    meta = obj.with_suffix(".meta")
    if not clean and _obj_is_fresh(src, obj, flags, dep, meta):
        return False
    subprocess.run([str(GXX), *flags, "-MMD", "-MF", str(dep), "-c", str(src), "-o", str(obj)], check=True)
    if strip_init_array:
        subprocess.run(["objcopy", "-R", ".init_array", "-R", ".init_array.*", str(obj)], check=True)
    meta.write_text("\0".join([str(src), *flags]))
    return True


def load_build_config() -> dict:
    return tomllib.loads((ROOT / "config" / "build.toml").read_text())


def tu_flags(cfg: dict, src: Path) -> list[str]:
    rel = src.resolve().relative_to(ROOT).as_posix() if src.resolve().is_relative_to(ROOT) else src.name
    out: list[str] = []
    for pattern, extra in cfg.get("tu_flags", {}).items():
        if fnmatch.fnmatch(rel, pattern):
            out += extra
    return out


HEADER_SUFFIXES = {".h", ".hh", ".hpp"}  # compiled on their own; .inl fragments only via an includer
HEADER_FLAGS = ["-x", "c++", "-fkeep-inline-functions"]  # emit every inline body a header defines
OUT_OF_SCOPE = {"havok", "plt", "crt", "std"}  # never ours (std: libstdc++ instantiations)


def headers(root: Path) -> list[Path]:
    return sorted(p for p in root.rglob("*") if p.suffix in HEADER_SUFFIXES and p.is_file())


def defined_functions(obj: Path, weak: bool = True) -> dict[str, int]:
    """Global (and, unless weak=False, weak: inline/template) function name -> size."""
    with obj.open("rb") as f:
        symtab = ELFFile(f).get_section_by_name(".symtab")
        assert isinstance(symtab, SymbolTableSection)
        return {
            s.name: s["st_size"]
            for s in symtab.iter_symbols()
            if s["st_info"]["type"] == "STT_FUNC"
            and s["st_info"]["bind"] in (("STB_GLOBAL", "STB_WEAK") if weak else ("STB_GLOBAL",))
            and s["st_shndx"] != "SHN_UNDEF"
        }


def demangle(names: list[str]) -> dict[str, str]:
    # Host c++filt: the Itanium ABI is stable and names are display-only
    # (crash reports, enable/disable lists), so no docker round trip.
    if not names:
        return {}
    r = subprocess.run(["c++filt"], input="\n".join(names), capture_output=True, text=True, check=False)
    out = r.stdout.splitlines() if r.returncode == 0 else names
    return dict(zip(names, out, strict=True))


def c_str(s: str) -> str:
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


TOOLCHAIN_SYMS = {
    "_GLOBAL_OFFSET_TABLE_",
    "__dso_handle",
    "atexit",
    "__cxa_atexit",
    "__cxa_finalize",
    "__stack_chk_fail",
    "_Unwind_Resume",
    "__gxx_personality_v0",
}


def target_runtime_symbols(target: Path) -> set[str]:
    """Symbols resolvable at runtime from the target executable and its shared libs."""
    syms = set(TOOLCHAIN_SYMS)
    paths: list[Path] = [target]
    r = subprocess.run(["ldd", str(target)], capture_output=True, text=True, check=False)
    if r.returncode == 0:
        for ln in r.stdout.splitlines():
            if "=>" in ln:
                p = Path(ln.split("=>", 1)[1].strip().split()[0])
                if p.is_file():
                    paths.append(p)
    for p in target.parent.glob("*.so*"):
        if p.is_file():
            paths.append(p)
    seen: set[Path] = set()
    for p in paths:
        rp = p.resolve()
        if rp in seen:
            continue
        seen.add(rp)
        try:
            with rp.open("rb") as f:
                ef = ELFFile(f)
                for sec_name in (".dynsym", ".symtab"):
                    sec = ef.get_section_by_name(sec_name)
                    if isinstance(sec, SymbolTableSection):
                        for s in sec.iter_symbols():
                            if s.name and s["st_shndx"] != "SHN_UNDEF":
                                syms.add(s.name)
        except (OSError, ELFError):
            pass
    return syms


def _obj_summary_one(args: tuple[Path, bool]) -> tuple[Path, dict]:
    """Single-pass cached ELF summary per .o file (avoids 3x repeated pyelftools scans)."""
    obj, clean = args
    cache = obj.with_suffix(".elf.json")
    if not clean and cache.exists():
        try:
            if cache.stat().st_mtime >= obj.stat().st_mtime:
                return obj, json.loads(cache.read_text())
        except (OSError, ValueError):
            pass

    defined_all: list[str] = []
    defined_objects: list[str] = []
    defined_funcs: dict[str, int] = {}
    all_undef: list[str] = []
    by_func: dict[str, set[str]] = {}
    with obj.open("rb") as f:
        ef = ELFFile(f)
        st = ef.get_section_by_name(".symtab")
        if isinstance(st, SymbolTableSection):
            syms = list(st.iter_symbols())
            funcs: dict[int, list[tuple[int, int, str]]] = {}
            for s in syms:
                if not s.name:
                    continue
                shndx = s["st_shndx"]
                bind = s["st_info"]["bind"]
                stype = s["st_info"]["type"]
                if shndx == "SHN_UNDEF":
                    all_undef.append(s.name)
                else:
                    if bind in ("STB_GLOBAL", "STB_WEAK"):
                        defined_all.append(s.name)
                        if stype == "STT_OBJECT":
                            defined_objects.append(s.name)
                        if stype == "STT_FUNC" and s["st_size"] > 0:
                            defined_funcs[s.name] = s["st_size"]
                    if stype == "STT_FUNC":
                        funcs.setdefault(shndx, []).append(
                            (s["st_value"], s["st_value"] + s["st_size"], s.name)
                        )
            for sec in ef.iter_sections():
                if not isinstance(sec, RelocationSection) or not sec.name.startswith(".rela.text"):
                    continue
                sh = sec["sh_info"]
                fn_list = funcs.get(sh, [])
                for rel in sec.iter_relocations():
                    s = syms[rel["r_info_sym"]]
                    if not s.name:
                        continue
                    if s["st_shndx"] != "SHN_UNDEF" and s["st_info"]["type"] != "STT_FUNC":
                        continue
                    off = rel["r_offset"]
                    for lo, hi, fn in fn_list:
                        if lo <= off < hi:
                            if s.name != fn:
                                by_func.setdefault(fn, set()).add(s.name)
                            break
    summary = {
        "defined_all": defined_all,
        "defined_objects": defined_objects,
        "defined_funcs": defined_funcs,
        "undef": all_undef,
        "refs_by_func": {fn: sorted(refs) for fn, refs in by_func.items()},
    }
    cache.write_text(json.dumps(summary))
    return obj, summary


def resolve_internal_symbols(
    tgt: compare.Target,
    src_jobs: list[tuple[Path, Path, list[str]]],
    obj_summaries: dict[Path, dict],
    defined_syms: set[str],
    runtime_syms: set[str],
    out: Path,
    cfg: dict,
    max_workers: int,
    clean: bool = False,
) -> tuple[dict[str, int], dict[str, int], set[str], dict[str, set[str]]]:
    """Resolve unexported internal target symbols (static/.part helpers & file-local globals).

    Returns (func_addrs, data_addrs, unresolved_syms, func_undef_refs).
    """
    missing_jobs: list[tuple[Path, Path, list[str]]] = []
    missing_syms: set[str] = set()
    func_undef_refs: dict[str, set[str]] = {}
    for src, obj, flags in src_jobs:
        summ = obj_summaries[obj]
        undef = set(summ["undef"])
        for fn, refs in summ["refs_by_func"].items():
            func_undef_refs.setdefault(fn, set()).update(refs)
        unres = undef - defined_syms - runtime_syms
        if unres:
            missing_jobs.append((src, obj, flags))
            missing_syms |= unres

    if not missing_syms:
        return {}, {}, set(), func_undef_refs

    # Recompile only the few TUs with unexported refs without -fPIC so relocation offsets
    # match the non-PIE target binary 1-to-1 inside byte-matched functions.
    nonpic_dir = out / "nonpic"
    nonpic_dir.mkdir(parents=True, exist_ok=True)
    np_jobs: list[tuple[Path, Path, list[str]]] = []
    for src, obj, flags in missing_jobs:
        np_flags = [fl for fl in flags if fl != "-fPIC"]
        np_jobs.append((src, nonpic_dir / obj.name, np_flags))

    def cc_np(job: tuple[Path, Path, list[str]]) -> bool:
        s, o, fl = job
        return _compile_unit(s, o, fl, clean=clean)

    with ThreadPoolExecutor(max_workers) as ex:
        list(ex.map(cc_np, np_jobs))

    hits: dict[str, set[tuple[str, int]]] = {}
    for _, np_obj, _ in np_jobs:
        hits_cache = np_obj.with_suffix(".hits.json")
        cached_hits: dict[str, list[list[object]]] | None = None
        if not clean and hits_cache.exists():
            try:
                if hits_cache.stat().st_mtime >= np_obj.stat().st_mtime:
                    cached_hits = json.loads(hits_cache.read_text())
            except (OSError, ValueError):
                cached_hits = None
        if cached_hits is not None:
            for sym_name, pairs in cached_hits.items():
                if sym_name in missing_syms:
                    hits.setdefault(sym_name, set()).update((str(k), int(a)) for k, a in pairs)
            continue

        obj_hits: dict[str, set[tuple[str, int]]] = {}
        of = compare.ObjFile(np_obj)
        try:
            for fn_name in defined_functions(np_obj):
                if not (func_undef_refs.get(fn_name, set()) & missing_syms):
                    continue
                loc = tgt.locate(fn_name)
                if loc is None:
                    continue
                addr, size = loc
                fn = of.func(fn_name)
                if len(fn.code) != size:
                    continue
                res = compare.compare(fn, tgt, addr, size)
                if res.status != "MATCH":
                    continue
                orig = tgt.img.read(addr, size)
                insns = compare._insn_ends(fn.code, 0)
                starts = [a for a, _ in insns]
                for r in fn.relocs:
                    sym = r["sym"]
                    if not sym.name or sym.name not in missing_syms:
                        continue
                    off, typ, add = r["offset"], r["type"], r["addend"]
                    width = 4 if typ in compare.PC_RELATIVE else compare.ABSOLUTE.get(typ)
                    if width is None or off + width > len(orig):
                        continue
                    ins = compare._containing(insns, starts, off)
                    if ins is None:
                        continue
                    val = int.from_bytes(orig[off : off + width], "little", signed=typ != "R_X86_64_32")
                    if typ in compare.PC_RELATIVE:
                        tail = ins[1] - off
                        ea = addr + ins[1] + val
                        k = add + tail
                        prev_b = orig[off - 1] if off > 0 else 0
                        kind = "func" if (typ == "R_X86_64_PLT32" or prev_b in (0xE8, 0xE9)) else "data"
                    else:
                        ea, k = val, add
                        kind = "data"
                    obj_hits.setdefault(sym.name, set()).add((kind, ea - k))
        finally:
            of.f.close()
        hits_cache.write_text(json.dumps({s: sorted([k, a] for k, a in v) for s, v in obj_hits.items()}))
        for sym_name, pairs in obj_hits.items():
            hits.setdefault(sym_name, set()).update(pairs)

    func_addrs: dict[str, int] = {}
    data_addrs: dict[str, int] = {}
    unresolved: set[str] = set()
    for sym in sorted(missing_syms):
        vals = hits.get(sym, set())
        addrs = {a for _, a in vals}
        if len(addrs) == 1:
            addr = next(iter(addrs))
            kinds = {k for k, _ in vals}
            if "func" in kinds:
                func_addrs[sym] = addr
            else:
                data_addrs[sym] = addr
        elif sym in equiv._KNOWN_STRIPPED_SYMS:
            addr, is_fn = equiv._KNOWN_STRIPPED_SYMS[sym]
            if is_fn:
                func_addrs[sym] = addr
            else:
                data_addrs[sym] = addr
        else:
            unresolved.add(sym)
            if len(addrs) > 1:
                print(
                    f"note: internal symbol {sym} had conflicting addresses {[hex(a) for a in sorted(addrs)]}: unresolved",
                    file=sys.stderr,
                )
    return func_addrs, data_addrs, unresolved, func_undef_refs


def gen_stubs(func_addrs: dict[str, int]) -> str:
    lines = [
        "/* Generated by tools/build_wbre.py. Do not edit. */",
        '.section .text.wbre_stubs,"ax",@progbits',
    ]
    for sym, addr in sorted(func_addrs.items()):
        lines += [
            f".globl {sym}",
            f".hidden {sym}",
            ".p2align 4",
            f"{sym}:",
            "    jmp *0(%rip)",
            f"    .quad {addr:#x}",
        ]
    lines.append("")
    return "\n".join(lines)


def gen_table(entries: list[dict], forwards: list[dict] | None = None) -> str:
    forwards = forwards or []
    lines = ["// Generated by tools/build_wbre.py. Do not edit.", '#include "wbre_table.h"', ""]
    for i, e in enumerate(entries):
        lines.append(f"extern char wbre_fn_{i}[] __asm__({c_str(e['symbol'])});")
    lines += ["", "const wbre_hook wbre_hooks[] = {"]
    for i, e in enumerate(entries):
        expect = ", ".join(f"0x{b:02x}" for b in e["expect"])
        lines.append(
            f"    {{{e['addr']:#x}UL, {e['size']}u, wbre_fn_{i}, {e['fn_size']}u, {c_str(e['name'])}, "
            f"{c_str(e['symbol'])}, {{{expect}}}}},"
        )
    if not entries:
        lines.append("    {0, 0, 0, 0, 0, 0, {0}},  // placeholder: C++98 has no empty arrays")
    lines += ["};", f"const unsigned int wbre_hook_count = {len(entries)}u;", ""]
    for i, e in enumerate(forwards):
        lines.append(f"extern char wbre_fwd_{i}[] __asm__({c_str(e['symbol'])});")
    lines += ["", "const wbre_forward wbre_forwards[] = {"]
    for i, e in enumerate(forwards):
        lines.append(f"    {{{e['addr']:#x}UL, wbre_fwd_{i}, {e['fn_size']}u, {c_str(e['symbol'])}}},")
    if not forwards:
        lines.append("    {0, 0, 0, 0},  // placeholder")
    lines += ["};", f"const unsigned int wbre_forward_count = {len(forwards)}u;", ""]
    return "\n".join(lines)


def resolve(tgt: compare.Target, units: dict[str, dict] | None, symbols: dict[str, int]) -> list[dict]:
    names = demangle(list(symbols))
    entries, errors = [], []
    seen: dict[int, str] = {}
    for sym in sorted(set(symbols)):
        loc = tgt.locate(sym)
        if loc is None:
            print(f"note: {sym} not named in target: built, not hooked", file=sys.stderr)
            continue
        addr, size = loc
        if addr in seen:  # alias of a symbol already hooked (e.g. C1 = C2)
            print(f"note: {sym} aliases {seen[addr]} at {addr:#x}: hooked once", file=sys.stderr)
            continue
        seen[addr] = sym
        if units is not None:
            u = units.get(sym)
            if u is None or int(u["addr"], 16) != addr:
                errors.append(f"{sym}: not a unit at {addr:#x}")
                continue
            if not u["hookable"]:
                print(f"note: {sym} unhookable {u['unhookable_reasons']}: built, not hooked", file=sys.stderr)
                continue
        elif size < 5:
            print(f"note: {sym} is {size} bytes (< 5): built, not hooked", file=sys.stderr)
            continue
        expect = tgt.img.read(addr, min(size, 16))
        entries.append(
            {
                "symbol": sym,
                "name": names[sym],
                "addr": addr,
                "size": size,
                "fn_size": symbols[sym],
                "expect": expect,
            }
        )
    if errors:
        raise SystemExit("\n".join(errors))
    return entries


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--src", default=str(ROOT / "src"), help="reconstructed source dir, or 'none'")
    ap.add_argument("--target", type=Path, help="target executable (default: pinned game binary)")
    ap.add_argument("--units", default=str(wbre_config.DATA / "units.json"), help="units.json, or 'none'")
    ap.add_argument("--out", type=Path, default=ROOT / "build" / "wbre")
    ap.add_argument(
        "--include-wip",
        action="store_true",
        help="also hook WBRE_WIP functions (default: off)",
    )
    ap.add_argument("--clean", action="store_true", help="ignore incremental .o cache and rebuild all units")
    ap.add_argument("-j", type=int, default=min(16, os.cpu_count() or 8))
    a = ap.parse_args(argv)

    cfg = load_build_config()
    out: Path = a.out.resolve()
    (out / "obj").mkdir(parents=True, exist_ok=True)
    target = a.target or wbre_config.require_target(wbre_config.load())
    units = None
    if a.units != "none":
        units = {}
        for u in json.loads(Path(a.units).read_text())["functions"]:
            # C1/C2 (D1/D2) constructor pairs share one body: index aliases too.
            for name in [u["symbol"], *u.get("aliases", [])]:
                if name:
                    units[name] = u

    srcs = [] if a.src == "none" else sorted(Path(a.src).resolve().rglob("*.cpp"))
    hooks = sorted((ROOT / "hook").glob("*.cpp"))
    warn = cfg["warnings"]
    jobs: list[tuple[Path, Path, list[str]]] = []
    base = Path(a.src).resolve() if srcs else ROOT
    for s in srcs:
        flags = ["-fPIC", *cfg["flags"]["src"], *tu_flags(cfg, s), *warn["src"]]
        tag = s.relative_to(base).with_suffix("").as_posix().replace("/", "__")
        jobs.append((s, out / "obj" / f"src_{tag}.o", flags))
    # Inline functions (weak in the original) live in headers: compile each header on its own
    # so every inline body is emitted, whether or not a .cpp uses it.
    hdrs = (
        [] if a.src == "none" else [h for d in (Path(a.src), ROOT / "include") for h in headers(d.resolve())]
    )
    for s in hdrs:
        flags = ["-fPIC", *cfg["flags"]["src"], *tu_flags(cfg, s), *warn["src"], *HEADER_FLAGS]
        tag = s.relative_to(ROOT).as_posix().replace("/", "__").replace(".", "_")
        jobs.append((s, out / "obj" / f"hdr_{tag}.o", flags))
    for s in hooks:
        flags = ["-fPIC", *cfg["flags"]["hook"], *warn["hook"], f"-I{ROOT / 'hook'}"]
        jobs.append((s, out / "obj" / f"hook_{s.stem}.o", flags))

    def cc(job: tuple[Path, Path, list[str]]) -> bool:
        src, obj, flags = job
        # Never run C++ static initializers from reconstructed game TUs inside libwbre.so:
        # the target executable already runs its own .init_array for shared globals.
        return _compile_unit(
            src, obj, flags, strip_init_array=obj.name.startswith(("src_", "hdr_")), clean=a.clean
        )

    with ThreadPoolExecutor(a.j) as ex:
        built = sum(ex.map(cc, jobs))
    print(f"note: compiled {built}/{len(jobs)} units ({len(jobs) - built} cached)", file=sys.stderr)

    # WBRE_WIP functions don't match yet: compiled (their callers keep real call sites), not hooked.
    wip = (
        set()
        if a.src == "none"
        else {
            n
            for f in lint_src.files([Path(a.src).resolve(), ROOT / "include"])
            for n in lint_src.wip_markers(f.read_text(errors="replace"))
        }
    )
    tgt = compare.Target(target)
    exe_dynsym: set[str] = set()
    with target.open("rb") as f:
        ds = ELFFile(f).get_section_by_name(".dynsym")
        if isinstance(ds, SymbolTableSection):
            exe_dynsym = {s.name for s in ds.iter_symbols() if s.name and s["st_shndx"] != "SHN_UNDEF"}
    with ProcessPoolExecutor(max_workers=a.j) as ex:
        obj_summaries = dict(ex.map(_obj_summary_one, [(o, a.clean) for _, o, _ in jobs]))
    defined_all: set[str] = set()
    shared_objects: set[str] = set()
    for _, o, _ in jobs:
        summ = obj_summaries[o]
        defined_all.update(summ["defined_all"])
        if o.name.startswith(("src_", "hdr_")):
            shared_objects.update(s for s in summ["defined_objects"] if s in exe_dynsym)
    src_jobs = [(s, o, fl) for s, o, fl in jobs if o.name.startswith(("src_", "hdr_"))]
    func_stubs, data_defs, unresolved_syms, func_undef_refs = resolve_internal_symbols(
        tgt,
        src_jobs,
        obj_summaries,
        defined_all | {"wbre_orig_operation_run"},
        target_runtime_symbols(target),
        out,
        cfg,
        a.j,
        clean=a.clean,
    )
    if func_stubs or data_defs:
        print(
            f"note: resolved {len(func_stubs)} internal func stubs and {len(data_defs)} internal data symbols",
            file=sys.stderr,
        )

    symbols: dict[str, int] = {}
    for _, o, _ in jobs:
        df = obj_summaries[o]["defined_funcs"]
        if o.name.startswith("src_"):
            symbols.update(df)
        elif o.name.startswith("hdr_"):
            symbols.update(
                (n, sz)
                for n, sz in df.items()
                if units is None or (n in units and units[n]["category"] not in OUT_OF_SCOPE)
            )
    fwd_syms: dict[str, int] = {}
    if not a.include_wip:
        for n in wip:
            if n in symbols:
                fwd_syms[n] = symbols.pop(n)
    if unresolved_syms:
        # Transitively exclude any function that reaches an unresolved (defsym=0) symbol,
        # including via intra-TU or cross-TU calls to WBRE_WIP helpers compiled into libwbre.so.
        tainted: set[str] = set(unresolved_syms)
        changed = True
        while changed:
            changed = False
            for fn_sym, refs in func_undef_refs.items():
                if fn_sym not in tainted and (refs & tainted):
                    tainted.add(fn_sym)
                    changed = True
        for fn_sym in sorted(symbols):
            if fn_sym in tainted:
                bad = func_undef_refs.get(fn_sym, set()) & tainted
                print(
                    f"note: {fn_sym} reaches unresolved {sorted(bad)}: built, not hooked",
                    file=sys.stderr,
                )
                fwd_syms[fn_sym] = symbols.pop(fn_sym)
    entries = resolve(tgt, units, symbols)
    forwards = []
    for sym, size in sorted(fwd_syms.items()):
        loc = tgt.locate(sym)
        if loc is not None and size >= 14:
            forwards.append({"symbol": sym, "addr": loc[0], "fn_size": size})
    print(f"note: forwarding {len(forwards)} unhooked functions to the target's originals", file=sys.stderr)
    table = out / "hooks_table.cpp"
    table_text = gen_table(entries, forwards)
    if not table.exists() or table.read_text() != table_text:
        table.write_text(table_text)
    tflags = ["-fPIC", *cfg["flags"]["hook"], *warn["hook"], f"-I{ROOT / 'hook'}"]
    jobs.append((table, out / "obj" / "hooks_table.o", tflags))
    cc(jobs[-1])

    extra_link_objs: list[Path] = []
    if func_stubs:
        stubs_s = out / "wbre_stubs.s"
        stubs_text = gen_stubs(func_stubs)
        stubs_o = out / "obj" / "wbre_stubs.o"
        if a.clean or not stubs_o.exists() or not stubs_s.exists() or stubs_s.read_text() != stubs_text:
            stubs_s.write_text(stubs_text)
            subprocess.run([str(GXX), "-c", str(stubs_s), "-o", str(stubs_o)], check=True)
        extra_link_objs.append(stubs_o)

    so = out / "libwbre.so"
    # Keep all functions local (never interpose on exe), but leave:
    # - global data objects that already exist in the target exe dynamic (so ld.so binds
    #   our GOT entries to the target exe's single true copy), and
    # - --defsym absolute symbols (data_defs / unresolved_syms) global so GNU ld keeps
    #   them as SHN_ABS (R_X86_64_GLOB_DAT / R_X86_64_64) instead of folding them into
    #   R_X86_64_RELATIVE (which ld.so would rebase by libwbre.so's load address!).
    global_syms = shared_objects | set(data_defs) | unresolved_syms
    if global_syms:
        vmap = out / "wbre.map"
        vmap.write_text(
            "{\n  global:\n" + "".join(f'    "{sym}";\n' for sym in sorted(global_syms)) + "  local: *;\n};\n"
        )
    else:
        vmap = ROOT / "hook" / "wbre.map"
    link = [str(GXX), "-shared", "-fPIC", f"-Wl,--version-script={vmap}"]
    for sym, addr in sorted(data_defs.items()):
        link.append(f"-Wl,--defsym,{sym}={addr:#x}")
    for sym in sorted(unresolved_syms):
        # Unresolved refs only remain in unhooked functions or placeholder vtables;
        # bind to 0 so ld.so does not abort on eager GLOB_DAT/vtable relocations.
        link.append(f"-Wl,--defsym,{sym}=0")
    subprocess.run(
        [*link, *[str(o) for _, o, _ in jobs], *[str(o) for o in extra_link_objs], "-o", str(so), "-ldl"],
        check=True,
    )

    cmds = [
        {
            "directory": str(ROOT),
            "file": str(s),
            "command": shlex.join([str(GXX), *f, "-c", str(s), "-o", str(o)]),
        }
        for s, o, f in jobs
    ]
    (out / "compile_commands.json").write_text(json.dumps(cmds, indent=1))
    wip_hooked = 0
    for e in entries:
        is_wip = e["symbol"] in wip
        if is_wip:
            wip_hooked += 1
        tag = " [WIP]" if is_wip else ""
        print(f"hook {e['addr']:#x} {e['size']:>5}  {e['name']}{tag}")
    wip_note = f", {wip_hooked} WIP" if a.include_wip else ""
    print(f"{so} ({len(entries)} hooks{wip_note})")
    return 0


if __name__ == "__main__":
    sys.exit(main())

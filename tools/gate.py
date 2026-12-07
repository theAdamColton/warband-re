"""Fast merge gate for src/ and include/ (what tools/mergeq.py runs, and what agents run locally).

  uv run tools/gate.py [--fix] [--base REV] [--json OUT] [-j N]    the whole gate
  uv run tools/gate.py [--fix] FILE...      the inner loop: these files only, uncached,
                                            every function's status and full diffs

Checks only what a src/include change can affect:

1. clang-format on the changed C++ files (all of them without --base);
   --fix runs `clang-format -i` on them first
2. strict lint_src on every src/ and include/ file (a text scan)
3. every src/*.cpp compiles with config/build.toml's flags; every .h/.hpp in
   src/ and include/ compiles on its own with -fkeep-inline-functions (so
   every inline body is emitted; headers must be self-contained, .inl
   fragments are checked through the header that includes them). Each
   function that maps to an in-scope target function must have the
   original's binding (weak = inline in a class/header or a template,
   global = out of line in a .cpp) and MATCH, unless the file or one of its
   includes marks it `// WBRE_WIP <symbol>: <what differs>`: then it is
   compiled (its callers keep their real call sites) but not counted, and it
   must not match (remove the marker once it does). A .cpp needs at least
   one counted function.

Step 3 is cached per file in build/gate/cache, keyed by the file, its
transitive local includes (resolved like GCC: the file's directory, then the
-iquote/-I directories in the flags), the flags, units.json and the
comparator, so a PR that touches one file recompiles one file (~0.2 s).
--json writes {"ok", "funcs": [matched symbols], "wip", "failures"} for the
merge queue. The full suite (tools/check.py) stays a human-side check.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import subprocess
import sys
import time
from collections.abc import Sequence
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from elftools.elf.elffile import ELFFile
from elftools.elf.sections import SymbolTableSection

import build_wbre
import compare
import equiv
import lint_src
import op_slice
import wbre_config

ROOT = wbre_config.ROOT
CACHE = ROOT / "build" / "gate" / "cache"
EQUIV_CACHE = ROOT / "build" / "gate" / "equiv"
EQUIV_ALLOWLIST = ROOT / "config" / "equiv_allowlist.txt"
OBJ = ROOT / "build" / "gate" / "obj"  # inside the repo: the docker toolchain only mounts the repo
GXX = str(ROOT / "tools" / "bin" / "wbre-g++")
CPP = {".c", ".cc", ".cpp", ".cxx"}
STANDALONE = build_wbre.HEADER_SUFFIXES  # .inl fragments are checked through their includer
INCLUDE_RE = re.compile(rb'^\s*#\s*include\s*([<"])([^">]+)[">]', re.MULTILINE)
GATE_VERSION = b"5"  # bump when the per-file check changes


def load_equiv_allowlist(path: Path = EQUIV_ALLOWLIST) -> set[str] | None:
    """Grandfathered WBRE_EQUIV symbols; None if no allowlist file exists."""
    if not path.is_file():
        return None
    out: set[str] = set()
    for line in path.read_text(errors="replace").splitlines():
        s = line.strip()
        if s and not s.startswith("#"):
            out.add(s)
    return out
HEADER_FLAGS = build_wbre.HEADER_FLAGS
OUT_OF_SCOPE = build_wbre.OUT_OF_SCOPE
SHAPE = {
    "weak": "define it inline (in the class body in a header) or as a template",
    "global": "define it out of line in a .cpp, not inline",
}


def include_dirs(flags: list[str]) -> tuple[list[Path], list[Path]]:
    """(-iquote dirs, -I dirs) from compiler flags, relative to the repo root."""
    quote: list[Path] = []
    angle: list[Path] = []
    it = iter(flags)
    for f in it:
        for opt, out in (("-iquote", quote), ("-I", angle)):
            if f == opt:
                out.append((ROOT / next(it, "")).resolve())
            elif f.startswith(opt):
                out.append((ROOT / f[len(opt) :]).resolve())
    return quote, angle


def includes(src: Path, flags: Sequence[str] = (), seen: set[Path] | None = None) -> set[Path]:
    """Transitive includes that resolve to a file in the tree, searched as GCC does:
    "x" in the including file's directory, then -iquote, then -I; <x> in -I only.
    Anything else is a system header of the pinned toolchain (part of the flags' meaning)."""
    seen = set() if seen is None else seen
    quote, angle = include_dirs(list(flags))
    for m in INCLUDE_RE.finditer(src.read_bytes()):
        name = m.group(2).decode()
        dirs = [src.parent, *quote, *angle] if m.group(1) == b'"' else angle
        for d in dirs:
            h = (d / name).resolve()
            if h.is_file():
                if h not in seen:
                    seen.add(h)
                    includes(h, flags, seen)
                break
    return seen


def cache_key(
    src: Path, flags: list[str], salt: bytes, seeds_by_sym: dict[str, list[int]] | None = None
) -> str:
    src_bytes = src.read_bytes()
    h = hashlib.sha256(salt + "\0".join(flags).encode() + b"\0" + src_bytes)
    equiv_syms: set[str] = set()
    if seeds_by_sym and b"WBRE_EQUIV" in src_bytes:
        equiv_syms.update(lint_src.equiv_markers(src_bytes.decode("utf-8", errors="replace")))
    for inc in sorted(includes(src, flags)):
        inc_bytes = inc.read_bytes()
        h.update(b"\0" + os.path.relpath(inc, src.parent).encode() + b"\0" + inc_bytes)
        if seeds_by_sym and b"WBRE_EQUIV" in inc_bytes:
            equiv_syms.update(lint_src.equiv_markers(inc_bytes.decode("utf-8", errors="replace")))
    if seeds_by_sym and equiv_syms:
        for sym in sorted(equiv_syms):
            seeds = seeds_by_sym.get(sym)
            if seeds:
                h.update(f"\0seed:{sym}:{','.join(hex(s) for s in seeds)}".encode())
    return h.hexdigest()[:32]


def bindings(obj: Path) -> dict[str, str]:
    """Defined global/weak function name -> 'global' | 'weak'."""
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


def check_file(
    src: Path,
    flags: list[str],
    key: str,
    tgt: compare.Target,
    units: dict[int, dict],
    syms: equiv.SymIndex | None = None,
    equiv_trials: int = 5,
    equiv_salt: bytes = b"",
    seeds_by_sym: dict[str, list[int]] | None = None,
    equiv_allowlist: set[str] | None = None,
    check_equiv_grandfathered: bool = True,
) -> dict:
    """{"ok", "funcs": MATCH symbols, "equiv": verified EQUIV symbols, "wip": WIP symbols,
    "lines": per-function status, "error"}."""
    header = src.suffix not in CPP
    src_text = src.read_text(errors="replace")
    inc_texts = [inc.read_text(errors="replace") for inc in includes(src, flags)]
    own_wip = lint_src.wip_markers(src_text)
    wip = own_wip | {s for t in inc_texts for s in lint_src.wip_markers(t)}
    own_equiv = lint_src.equiv_markers(src_text)
    equiv_set = own_equiv | {s for t in inc_texts for s in lint_src.equiv_markers(t)}
    obj = OBJ / f"{key}.o"
    obj.parent.mkdir(parents=True, exist_ok=True)
    cmd = [GXX, *flags, *(HEADER_FLAGS if header else []), "-c", str(src), "-o", str(obj)]
    r = subprocess.run(cmd, capture_output=True, text=True, check=False, cwd=ROOT)
    if r.returncode:
        hint = "\n(headers are compiled on their own: include what they use)" if header else ""
        return {
            "ok": False,
            "funcs": [],
            "equiv": [],
            "wip": [],
            "lines": [],
            "error": f"compile failed:\n{r.stderr.strip()}{hint}",
        }
    funcs: list[str] = []
    equiv_funcs: list[str] = []
    marked: list[str] = []
    lines: list[str] = []
    bad: list[str] = []
    try:
        of = compare.ObjFile(obj)
        defined = bindings(obj)
        for n in sorted(own_wip - set(defined)):
            bad.append(f"{n}: WBRE_WIP marker for a function this file doesn't define")
        for n in sorted(own_equiv - set(defined)):
            bad.append(f"{n}: WBRE_EQUIV marker for a function this file doesn't define")
        for n in sorted(own_wip & own_equiv):
            bad.append(f"{n}: marked both WBRE_WIP and WBRE_EQUIV")
        for n, bind in sorted(defined.items()):
            loc = tgt.locate(n)
            u = units.get(loc[0]) if loc else None
            if loc is None or u is None or u["category"] in OUT_OF_SCOPE:
                continue
            if header and bind == "global":
                err = f"{n}: a non-inline function defined in a header; move it to a .cpp"
            elif u["binding"] and bind != u["binding"]:
                err = f"{n}: ours is {bind}, the original {u['binding']}: {SHAPE[u['binding']]}"
            else:
                fn = of.func(n)
                res = compare.compare(fn, tgt, *loc)
                if n in equiv_set and n not in wip:
                    if res.status == "MATCH":
                        err = f"{n}: MATCHes now; remove its WBRE_EQUIV marker"
                    elif n not in own_equiv:
                        # Included header's WBRE_EQUIV inline function: verified
                        # when its owning header is checked standalone; avoid re-fuzzing in every includer.
                        equiv_funcs.append(n)
                        lines.append(f"EQUIV {n} (inherited)")
                        continue
                    elif equiv_allowlist is not None and n not in equiv_allowlist:
                        err = (
                            f"{n}: new WBRE_EQUIV markers are prohibited "
                            f"(not in config/equiv_allowlist.txt); match bytes exactly for MATCH"
                        )
                    elif n == "_ZN9Operation3runEPxRKiRi":
                        impl_ops = sorted(op_slice.implemented_opcodes(ROOT))
                        if not impl_ops:
                            err = f"{n}: no implemented opcodes in src/game/ops/*.inc"
                        else:
                            fp = equiv.obj_fingerprint(fn, tgt, *loc)
                            op_trials = max(1, min(equiv_trials, 3))
                            total_ms = 0.0
                            cached_cnt = 0
                            op_err: str | None = None
                            for op in impl_ops:
                                seed_key = f"{n}#op={op}"
                                eh = hashlib.sha256(equiv_salt)
                                eh.update(f"{fp}\0op={op}".encode())
                                for s in seeds_by_sym.get(seed_key) or () if seeds_by_sym else ():
                                    eh.update(f"\0{s:#x}".encode())
                                ec_path = EQUIV_CACHE / f"{eh.hexdigest()[:32]}.json"
                                cached_eq = None
                                if ec_path.exists():
                                    try:
                                        cached_eq = json.loads(ec_path.read_text())
                                    except (OSError, ValueError):
                                        cached_eq = None
                                if cached_eq and cached_eq.get("trials", 0) >= op_trials:
                                    cached_cnt += 1
                                    continue
                                if syms is None:
                                    syms = equiv.SymIndex(tgt, wbre_config.DATA)
                                eq_res = equiv.check_equiv(
                                    fn,
                                    tgt,
                                    *loc,
                                    syms=syms,
                                    runs=48,
                                    budget_ms=250.0,
                                    trials=op_trials,
                                    opcode=op,
                                )
                                total_ms += eq_res.elapsed_ms
                                if eq_res.status != "EQUIV":
                                    op_err = f"opcode {op} ({op:#x}): " + equiv.render(eq_res)
                                    break
                                EQUIV_CACHE.mkdir(parents=True, exist_ok=True)
                                tmp_ec = ec_path.with_suffix(f".{os.getpid()}.tmp")
                                tmp_ec.write_text(json.dumps({"trials": op_trials, "op": op}))
                                tmp_ec.replace(ec_path)
                            if op_err is None:
                                equiv_funcs.append(n)
                                lines.append(
                                    f"EQUIV {n} ({len(impl_ops)} opcodes, {cached_cnt} cached, {total_ms:.0f}ms)"
                                )
                                continue
                            err = op_err
                    elif equiv_allowlist is not None and not check_equiv_grandfathered:
                        equiv_funcs.append(n)
                        lines.append(f"EQUIV {n} (grandfathered)")
                        continue
                    else:
                        fp = equiv.obj_fingerprint(fn, tgt, *loc)
                        eh = hashlib.sha256(equiv_salt)
                        eh.update(fp.encode())
                        for s in (seeds_by_sym or {}).get(n, ()):
                            eh.update(f"\0{s:#x}".encode())
                        ec_path = EQUIV_CACHE / f"{eh.hexdigest()[:32]}.json"
                        cached_eq = None
                        if ec_path.exists():
                            try:
                                cached_eq = json.loads(ec_path.read_text())
                            except (OSError, ValueError):
                                cached_eq = None
                        if cached_eq and cached_eq.get("trials", 0) >= equiv_trials:
                            equiv_funcs.append(n)
                            tb_c, tb_n = cached_eq.get("cov", (0, 0))
                            lines.append(f"EQUIV {n} (cached, cov={tb_c}/{tb_n})")
                            continue
                        if syms is None:
                            syms = equiv.SymIndex(tgt, wbre_config.DATA)
                        eq_res = equiv.check_equiv(fn, tgt, *loc, syms=syms, trials=equiv_trials)
                        if eq_res.status == "EQUIV":
                            equiv_funcs.append(n)
                            tb_c, tb_n = eq_res.target_blocks
                            EQUIV_CACHE.mkdir(parents=True, exist_ok=True)
                            tmp_ec = ec_path.with_suffix(f".{os.getpid()}.tmp")
                            tmp_ec.write_text(json.dumps({"trials": equiv_trials, "cov": [tb_c, tb_n]}))
                            tmp_ec.replace(ec_path)
                            lines.append(f"EQUIV {n} ({eq_res.elapsed_ms:.0f}ms, cov={tb_c}/{tb_n})")
                            continue
                        err = equiv.render(eq_res)
                elif n in wip:
                    marked.append(n)
                    if res.status == "MATCH":
                        err = f"{n}: MATCHes now; remove its WBRE_WIP marker"
                    else:
                        lines.append(f"WIP   {n}")
                        continue
                elif res.status != "MATCH":
                    err = compare.render(res)
                else:
                    funcs.append(n)
                    lines.append(f"MATCH {n}")
                    continue
            bad.append(err)
            lines.append(f"FAIL  {n}")
    finally:
        obj.unlink(missing_ok=True)
    if not funcs and not equiv_funcs and not header and not bad:
        bad.append("no counted function: a .cpp needs at least one function that MATCHes or is WBRE_EQUIV")
    return {
        "ok": not bad,
        "funcs": funcs,
        "equiv": equiv_funcs,
        "wip": marked,
        "lines": lines,
        "error": "\n\n".join(bad),
    }


def changed_files(base: str) -> list[Path]:
    out = subprocess.run(
        ["git", "diff", "--name-only", "--diff-filter=d", f"{base}...HEAD", "--", "src", "include"],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=True,
    ).stdout.split()
    return [ROOT / p for p in out]


def load_units(path: Path) -> dict[int, dict]:
    return {int(u["addr"], 16): u for u in json.loads(path.read_text())["functions"]}


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("files", nargs="*", type=Path, help="check only these (uncached, verbose)")
    ap.add_argument("--base", help="only clang-format files changed since this rev")
    ap.add_argument("--fix", action="store_true", help="clang-format -i the checked files first")
    ap.add_argument("--json", type=Path)
    ap.add_argument(
        "--equiv-trials",
        type=int,
        default=5,
        help="random-seed trials per WBRE_EQUIV function (default: 5)",
    )
    ap.add_argument(
        "--check-equiv",
        action="store_true",
        help="re-run Unicorn equiv fuzzing on grandfathered WBRE_EQUIV functions (skipped by default)",
    )
    default_jobs = int(os.environ.get("WBRE_JOBS", "0") or 0) or (
        min(4, os.cpu_count() or 4) if os.environ.get("SANDBOX") else (os.cpu_count() or 4)
    )
    ap.add_argument("-j", "--jobs", type=int, default=default_jobs)
    a = ap.parse_args(argv)
    t0 = time.time()
    failures: list[str] = []

    cxx = lint_src.files([ROOT / "src", ROOT / "include"])
    if a.files:
        fmt = [f.resolve() for f in a.files if f.suffix in lint_src.SUFFIXES]
    elif a.base:
        fmt = [f for f in changed_files(a.base) if f.suffix in lint_src.SUFFIXES]
    else:
        fmt = cxx
    if fmt and a.fix:
        subprocess.run(["clang-format", "-i", *map(str, fmt)], check=False)
    if fmt:
        r = subprocess.run(
            ["clang-format", "--dry-run", "--Werror", *map(str, fmt)],
            capture_output=True,
            text=True,
            check=False,
        )
        if r.returncode:
            failures.append(f"clang-format (fix: uv run tools/gate.py --fix):\n{r.stderr.strip()}")
    for f in fmt if a.files else cxx:
        for line, msg in lint_src.lint_text(f.read_text(errors="replace"), strict=True):
            failures.append(f"lint_src: {f.relative_to(ROOT)}:{line}: {msg}")

    cfg = build_wbre.load_build_config()
    units_path = wbre_config.DATA / "units.json"
    units_hash = hashlib.sha256(units_path.read_bytes()).digest()
    equiv_bytes = (ROOT / "tools" / "equiv.py").read_bytes()
    equiv_salt = hashlib.sha256(equiv_bytes + b"\0" + units_hash).digest()
    equiv_allowlist = load_equiv_allowlist()
    check_equiv_gf = a.check_equiv or equiv_allowlist is None
    allowlist_bytes = EQUIV_ALLOWLIST.read_bytes() if EQUIV_ALLOWLIST.is_file() else b""
    salt = GATE_VERSION + b"\0" + (ROOT / "tools" / "compare.py").read_bytes()
    salt += b"\0" + equiv_bytes
    salt += b"\0" + units_hash
    salt += b"\0" + allowlist_bytes + (b"\x01" if check_equiv_gf else b"\x00")
    seeds_by_sym = equiv.load_regression_seeds()
    if a.files:
        sources = [f.resolve() for f in a.files if f.suffix in CPP | STANDALONE]
        if any(f.suffix == ".inc" and "ops" in f.parts for f in a.files):
            op_run_cpp = (ROOT / "src" / "game" / "operation_run.cpp").resolve()
            if op_run_cpp.is_file() and op_run_cpp not in sources:
                sources.append(op_run_cpp)
    else:
        sources = sorted((ROOT / "src").rglob("*.cpp")) + [f for f in cxx if f.suffix in STANDALONE]
    jobs = []
    for src in sources:
        flags = [*cfg["flags"]["src"], *build_wbre.tu_flags(cfg, src)]
        jobs.append((src, flags, cache_key(src, flags, salt, seeds_by_sym)))
    todo = jobs if a.files else [j for j in jobs if not (CACHE / f"{j[2]}.json").exists()]
    results: dict[str, dict] = {}
    if todo:
        tgt = compare.Target(wbre_config.require_target(wbre_config.load()), units_path)
        units = load_units(units_path)
        # Share one SymIndex across worker threads only if we will actually run Unicorn equiv
        syms = None
        if check_equiv_gf and any("WBRE_EQUIV" in j[0].read_text(errors="replace") for j in todo):
            syms = equiv.SymIndex(tgt, wbre_config.DATA)
        elif any("_ZN9Operation3runEPxRKiRi" in j[0].read_text(errors="replace") for j in todo):
            syms = equiv.SymIndex(tgt, wbre_config.DATA)
        CACHE.mkdir(parents=True, exist_ok=True)
        with ThreadPoolExecutor(a.jobs) as ex:
            for (_src, _flags, key), res in zip(
                todo,
                ex.map(
                    lambda j: check_file(
                        j[0],
                        j[1],
                        j[2],
                        tgt,
                        units,
                        syms,
                        a.equiv_trials,
                        equiv_salt,
                        seeds_by_sym,
                        equiv_allowlist,
                        check_equiv_gf,
                    ),
                    todo,
                ),
                strict=True,
            ):
                results[key] = res
                if res["ok"]:
                    (CACHE / f"{key}.json").write_text(json.dumps(res))
    funcs: set[str] = set()  # an inline function is emitted by its header and by every user
    equiv_all: set[str] = set()
    wip: set[str] = set()
    for src, _flags, key in jobs:
        res = results.get(key) or json.loads((CACHE / f"{key}.json").read_text())
        if a.files:
            print(f"{src.relative_to(ROOT)}")
            for line in res.get("lines", []):
                print(f"  {line}")
        wip.update(res.get("wip", []))
        if res["ok"]:
            funcs.update(res["funcs"])
            equiv_all.update(res.get("equiv", []))
        else:
            failures.append(f"{src.relative_to(ROOT)}: {res['error']}")

    ok = not failures
    for f in failures:
        print(f"FAIL {f}\n")
    equiv_part = f", {len(equiv_all)} EQUIV" if equiv_all else ""
    print(
        f"gate: {'PASS' if ok else 'FAIL'}  {len(jobs)} files ({len(todo)} compiled, {len(jobs) - len(todo)} cached),"
        f" {len(funcs)} functions MATCH{equiv_part}, {len(wip)} WIP, {time.time() - t0:.1f}s"
    )
    if a.json:
        a.json.write_text(
            json.dumps(
                {
                    "ok": ok,
                    "funcs": sorted(funcs),
                    "equiv": sorted(equiv_all),
                    "wip": sorted(wip),
                    "failures": failures,
                }
            )
        )
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())

"""Fast merge gate for src/ and include/ (what tools/mergeq.py runs, and what agents run locally).

  uv run tools/gate.py [--base REV] [--json OUT] [-j N]

Checks only what a src/include change can affect:

1. clang-format on the changed C++ files (all of them without --base)
2. strict lint_src on every src/ and include/ file (a text scan)
3. every src/*.cpp compiles with config/build.toml's flags, maps at least one
   global function to the target, and every such function MATCHes

Step 3 is cached per file in build/gate/cache, keyed by the file, its
transitive "local" includes, the flags, and the comparator, so a PR that
touches one file recompiles one file (~0.2 s). Prints the result; --json
writes {"ok", "funcs": [matched symbols], "failures"} for the merge queue.
The full suite (tools/check.py) stays a human-side check.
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
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import build_wbre
import compare
import lint_src
import wbre_config

ROOT = wbre_config.ROOT
CACHE = ROOT / "build" / "gate" / "cache"
OBJ = ROOT / "build" / "gate" / "obj"  # inside the repo: the docker toolchain only mounts the repo
GXX = str(ROOT / "tools" / "bin" / "wbre-g++")
INCLUDE_RE = re.compile(rb'^\s*#\s*include\s*"([^"]+)"', re.MULTILINE)
GATE_VERSION = b"1"  # bump when the per-file check changes


def includes(src: Path, seen: set[Path] | None = None) -> set[Path]:
    """Transitive quote-includes resolved relative to the including file (no -I for src/)."""
    seen = set() if seen is None else seen
    for m in INCLUDE_RE.finditer(src.read_bytes()):
        h = (src.parent / m.group(1).decode()).resolve()
        if h.is_file() and h not in seen:
            seen.add(h)
            includes(h, seen)
    return seen


def cache_key(src: Path, flags: list[str], salt: bytes) -> str:
    h = hashlib.sha256(salt + "\0".join(flags).encode() + b"\0" + src.read_bytes())
    for inc in sorted(includes(src)):
        h.update(b"\0" + os.path.relpath(inc, src.parent).encode() + b"\0" + inc.read_bytes())
    return h.hexdigest()[:32]


def check_file(src: Path, flags: list[str], key: str, tgt: compare.Target) -> dict:
    obj = OBJ / f"{key}.o"
    obj.parent.mkdir(parents=True, exist_ok=True)
    r = subprocess.run(
        [GXX, *flags, "-c", str(src), "-o", str(obj)], capture_output=True, text=True, check=False
    )
    if r.returncode:
        return {"ok": False, "funcs": [], "error": f"compile failed:\n{r.stderr.strip()}"}
    try:
        of = compare.ObjFile(obj)
        funcs = [n for n in build_wbre.defined_functions(obj, weak=False) if tgt.locate(n)]
        bad = []
        for n in funcs:
            addr, size = tgt.locate(n) or (0, 0)
            res = compare.compare(of.func(n), tgt, addr, size)
            if res.status != "MATCH":
                bad.append(compare.render(res))
    finally:
        obj.unlink(missing_ok=True)
    if not funcs:
        return {"ok": False, "funcs": [], "error": "no global function maps to the target"}
    if bad:
        return {"ok": False, "funcs": [], "error": "\n\n".join(bad)}
    return {"ok": True, "funcs": sorted(funcs), "error": ""}


def changed_files(base: str) -> list[Path]:
    out = subprocess.run(
        ["git", "diff", "--name-only", "--diff-filter=d", f"{base}...HEAD", "--", "src", "include"],
        cwd=ROOT,
        capture_output=True,
        text=True,
        check=True,
    ).stdout.split()
    return [ROOT / p for p in out]


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--base", help="only clang-format files changed since this rev")
    ap.add_argument("--json", type=Path)
    ap.add_argument("-j", "--jobs", type=int, default=os.cpu_count() or 4)
    a = ap.parse_args(argv)
    t0 = time.time()
    failures: list[str] = []

    cxx = lint_src.files([ROOT / "src", ROOT / "include"])
    fmt = [f for f in changed_files(a.base) if f.suffix in lint_src.SUFFIXES] if a.base else cxx
    if fmt:
        r = subprocess.run(
            ["clang-format", "--dry-run", "--Werror", *map(str, fmt)],
            capture_output=True,
            text=True,
            check=False,
        )
        if r.returncode:
            failures.append(f"clang-format (fix: clang-format -i FILE):\n{r.stderr.strip()}")
    for f in cxx:
        for line, msg in lint_src.lint_text(f.read_text(errors="replace"), strict=True):
            failures.append(f"lint_src: {f.relative_to(ROOT)}:{line}: {msg}")

    cfg = build_wbre.load_build_config()
    salt = GATE_VERSION + b"\0" + (ROOT / "tools" / "compare.py").read_bytes()
    jobs = []
    for src in sorted((ROOT / "src").rglob("*.cpp")):
        flags = [*cfg["flags"]["src"], *build_wbre.tu_flags(cfg, src)]
        jobs.append((src, flags, cache_key(src, flags, salt)))
    todo = [j for j in jobs if not (CACHE / f"{j[2]}.json").exists()]
    if todo:
        tgt = compare.Target(wbre_config.require_target(wbre_config.load()), ROOT / "build" / "units.json")
        CACHE.mkdir(parents=True, exist_ok=True)
        with ThreadPoolExecutor(a.jobs) as ex:
            for (_src, _flags, key), res in zip(
                todo, ex.map(lambda j: check_file(*j, tgt), todo), strict=True
            ):
                (CACHE / f"{key}.json").write_text(json.dumps(res))
    funcs: list[str] = []
    for src, _flags, key in jobs:
        res = json.loads((CACHE / f"{key}.json").read_text())
        if res["ok"]:
            funcs += res["funcs"]
        else:
            failures.append(f"{src.relative_to(ROOT)}: {res['error']}")

    ok = not failures
    for f in failures:
        print(f"FAIL {f}\n")
    print(
        f"gate: {'PASS' if ok else 'FAIL'}  {len(jobs)} files ({len(todo)} compiled, {len(jobs) - len(todo)} cached),"
        f" {len(funcs)} functions MATCH, {time.time() - t0:.1f}s"
    )
    if a.json:
        a.json.write_text(json.dumps({"ok": ok, "funcs": sorted(funcs), "failures": failures}))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())

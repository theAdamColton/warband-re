"""I4 flag discovery: compile sources under a matrix of GCC flag sets and
compare every defined function against the target.

Match-build style: non-PIC, -c, no hook flags. For each source file prints
which flag sets make *all* its comparable functions MATCH, and per function
which sets match. Flags that every matching set shares are the TU's flags.

  uv run tools/flags.py src/tinyxml/tinyxml.cpp ...   (default: every src/ file)
  uv run tools/flags.py --show src/rgl/rgl_sound.cpp  # with the per-function diff for the base set
"""

from __future__ import annotations

import argparse
import itertools
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import build_wbre
import compare
import wbre_config

ROOT = wbre_config.ROOT
OUT = ROOT / "build" / "flags"
GXX = str(ROOT / "tools" / "bin" / "wbre-g++")
FIXED = ["-D_FORTIFY_SOURCE=2"]  # proven by the binary's __*_chk imports
DIMS: list[list[str]] = [
    ["-O2", "-O3", "-Os", "-O1"],
    ["-fstack-protector-strong", "-fstack-protector", "-fno-stack-protector"],
    ["", "-fno-optimize-sibling-calls"],
    ["", "-ffast-math"],  # ruled out: 209 functions divide by .rodata constants
    ["", "-fno-strict-aliasing"],
]


def flag_sets() -> list[tuple[str, ...]]:
    return [tuple(f for f in combo if f) for combo in itertools.product(*DIMS)]


def describe(ok: set[tuple[str, ...]]) -> str:
    """Per dimension, the values seen in matching sets ('*' = any).

    Dimensions after the first are reported among the -O2 sets only (the
    settled level), else -O1 sets, which never tail-call, would make e.g.
    the sibling-call dimension look free.
    """
    parts = []
    o2 = {s for s in ok if "-O2" in s}
    for i, dim in enumerate(DIMS):
        pool = ok if i == 0 or not o2 else o2
        seen = [
            v or "(default)"
            for v in dim
            if any((v in s) if v else not (set(dim) - {""}) & set(s) for s in pool)
        ]
        if len(seen) < len(dim):
            parts.append(("" if i == 0 or not o2 else "@O2:") + "|".join(seen))
    return " ".join(parts) or "any"


def obj_path(src: Path, flags: tuple[str, ...]) -> Path:
    tag = "_".join(f.lstrip("-").replace("=", "") for f in flags) or "none"
    rel = src.resolve().relative_to(ROOT).with_suffix(".o")
    return OUT / tag / str(rel).replace("/", "__")


def compile_one(job: tuple[Path, tuple[str, ...]]) -> tuple[Path, tuple[str, ...], Path, str]:
    src, flags = job
    obj = obj_path(src, flags)
    obj.parent.mkdir(parents=True, exist_ok=True)
    r = subprocess.run(
        [GXX, *flags, *FIXED, "-c", str(src.resolve()), "-o", str(obj)],
        capture_output=True,
        text=True,
        check=False,
    )
    return src, flags, obj, r.stderr if r.returncode else ""


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("sources", nargs="*", type=Path)
    ap.add_argument("--show", action="store_true", help="print diffs for the first flag set")
    ap.add_argument("-j", type=int, default=8)
    a = ap.parse_args(argv)
    sources = a.sources or sorted((ROOT / "src").rglob("*.cpp"))
    sets = flag_sets()
    tgt = compare.Target(wbre_config.require_target(wbre_config.load()), wbre_config.DATA / "units.json")

    with ThreadPoolExecutor(a.j) as ex:
        built = list(ex.map(compile_one, [(s, f) for s in sources for f in sets]))
    errors = {(s, e) for s, _, _, e in built if e}
    for s, e in sorted(errors):
        print(f"{s}: compile error\n{e}")
    if errors:
        return 2

    rc = 0
    for src in sources:
        rows = [(f, o) for s, f, o, _ in built if s == src]
        # Out-of-line definitions only: inline header helpers (weak) aren't what the file reconstructs.
        funcs = [n for n in build_wbre.defined_functions(rows[0][1], weak=False) if tgt.locate(n)]
        per_fn: dict[str, list[tuple[str, ...]]] = {n: [] for n in funcs}
        for flags, obj in rows:
            of = compare.ObjFile(obj)
            for n in funcs:
                addr, size = tgt.locate(n) or (0, 0)
                res = compare.compare(of.func(n), tgt, addr, size)
                if res.status == "MATCH":
                    per_fn[n].append(flags)
                elif a.show and flags == rows[0][0]:
                    print(compare.render(res))
        common = set(sets)
        for ok in per_fn.values():
            common &= set(ok)
        print(f"\n== {src.resolve().relative_to(ROOT)}  ({len(funcs)} functions)")
        if common:
            print(f"  all match with {len(common)}/{len(sets)} sets: {describe(common)}")
        else:
            rc = 1
            print("  no single flag set matches every function")
        for n, ok in per_fn.items():
            print(
                f"  {'ok ' if ok else 'NO '} {len(ok):2d}/{len(sets)}  {n}  {describe(set(ok)) if ok else ''}"
            )
    return rc


if __name__ == "__main__":
    sys.exit(main())

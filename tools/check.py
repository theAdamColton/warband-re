"""Run every check: ruff, ruff format, ty, clang-format, lint_src, clang-tidy, pytest.

clang-tidy runs when build/wbre/compile_commands.json exists (tools/build_wbre.py).

Usage:
  uv run tools/check.py          # check only; exit 1 if anything fails
  uv run tools/check.py --fix    # apply ruff/clang-format fixes first
  uv run tools/check.py --fast   # skip pytest
"""

from __future__ import annotations

import argparse
import subprocess
import sys
import time

import lint_src
import wbre_config

ROOT = wbre_config.ROOT


def cxx_files() -> list[str]:
    return [str(f) for f in lint_src.files([ROOT / d for d in lint_src.DEFAULT_DIRS])]


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--fix", action="store_true")
    ap.add_argument("--fast", action="store_true", help="skip pytest")
    a = ap.parse_args(argv)

    cxx = cxx_files()
    if a.fix:
        subprocess.run(["ruff", "check", "--fix", "-q", "."], cwd=ROOT, check=False)
        subprocess.run(["ruff", "format", "-q", "."], cwd=ROOT, check=False)
        if cxx:
            subprocess.run(["clang-format", "-i", *cxx], cwd=ROOT, check=False)

    steps = [
        ("ruff", ["ruff", "check", "-q", "."]),
        ("ruff format", ["ruff", "format", "--check", "-q", "."]),
        ("ty", ["ty", "check", "-q"]),
        ("lint_src", [sys.executable, str(ROOT / "tools" / "lint_src.py")]),
    ]
    if cxx:
        steps.insert(3, ("clang-format", ["clang-format", "--dry-run", "--Werror", *cxx]))
    if (ROOT / "build" / "wbre" / "compile_commands.json").exists():
        steps.append(("clang-tidy", [sys.executable, str(ROOT / "tools" / "tidy.py")]))
    else:
        print("skip clang-tidy     (run tools/build_wbre.py first)")
    if not a.fast:
        steps.append(("pytest", [sys.executable, "-m", "pytest", "-q"]))

    failed = []
    for name, cmd in steps:
        t = time.perf_counter()
        r = subprocess.run(cmd, cwd=ROOT, check=False, capture_output=True, text=True)
        ok = r.returncode == 0
        print(f"{'ok  ' if ok else 'FAIL'} {name:<13} {time.perf_counter() - t:5.1f}s")
        if not ok:
            failed.append(name)
            print((r.stdout + r.stderr).rstrip()[-4000:])
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())

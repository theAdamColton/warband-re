"""Ban constructs that would let reconstructed C++ cheat the byte match.

The match must come from ordinary source compiled with per-TU flags, as the
original was. Banned in reconstructed code (src/, include/, test fixtures):

- inline assembly: asm / __asm / __asm__
- per-function or per-region optimisation overrides:
  #pragma GCC optimize / push_options / pop_options / target
  __attribute__((optimize(...))) / __attribute__((target(...)))

Comments and string/char literals are blanked first (line structure kept),
so mentioning these in a comment or string is fine.

Usage: uv run tools/lint_src.py [PATH ...]    (exit 1 on any finding)
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

import wbre_config

DEFAULT_DIRS = ["src", "include", "hook", "e2e", "tests/fixtures"]
SUFFIXES = {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".inl"}

RULES = [
    (re.compile(r"\b(?:asm|__asm|__asm__)\b"), "inline assembly"),
    (
        re.compile(r"#\s*pragma\s+GCC\s+(?:optimize|push_options|pop_options|target)\b"),
        "#pragma GCC optimisation override",
    ),
    (
        re.compile(r"__attribute__\s*\(\((?:[^;{}]*?[,(\s])?(?:__)?(?:optimize|target)(?:__)?\s*\("),
        "__attribute__ optimize/target",
    ),
]


def strip(src: str) -> str:
    """Blank comments and string/char literals, keeping every newline."""
    out: list[str] = []
    i, n = 0, len(src)
    while i < n:
        c = src[i]
        two = src[i : i + 2]
        if two == "//":
            j = src.find("\n", i)
            i = n if j < 0 else j
        elif two == "/*":
            j = src.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r"[^\n]", " ", src[i:j]))
            i = j
        elif c in "\"'":
            j = i + 1
            while j < n and src[j] != c and src[j] != "\n":
                j += 2 if src[j] == "\\" else 1
            j = min(j + 1, n)
            out.append(c + " " * max(0, j - i - 2) + (c if j - i >= 2 else ""))
            i = j
        else:
            out.append(c)
            i += 1
    return "".join(out)


def lint_text(text: str) -> list[tuple[int, str]]:
    """(line, message) findings. Joins backslash-continued lines first."""
    found = []
    clean = strip(text)
    for rx, msg in RULES:
        for m in rx.finditer(clean.replace("\\\n", "  ")):
            found.append((clean.count("\n", 0, m.start()) + 1, msg))
    return sorted(found)


def files(paths: list[Path]) -> list[Path]:
    out = []
    for p in paths:
        if p.is_dir():
            out += [f for f in p.rglob("*") if f.suffix in SUFFIXES and f.is_file()]
        elif p.is_file():
            out.append(p)
    return sorted(out)


def main(argv: list[str] | None = None) -> int:
    args = sys.argv[1:] if argv is None else argv
    paths = [Path(a) for a in args] or [wbre_config.ROOT / d for d in DEFAULT_DIRS]
    bad = 0
    for f in files(paths):
        for line, msg in lint_text(f.read_text(errors="replace")):
            print(f"{f}:{line}: {msg}")
            bad += 1
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())

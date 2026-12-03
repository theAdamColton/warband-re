"""Ban constructs that would let reconstructed C++ cheat the byte match.

The match must come from ordinary source compiled with per-TU flags, as the
original was. Banned in reconstructed code (src/, include/, test fixtures):

- inline assembly: asm / __asm / __asm__
- per-function or per-region optimisation overrides:
  #pragma GCC optimize / push_options / pop_options / target
  __attribute__((optimize(...))) / __attribute__((target(...))) / [[gnu::optimize/target]]
Inlining and placement attributes (noinline, always_inline, flatten, cold, ...)
are allowed: readable, and the match is still exact.

Comments and string/char literals are blanked first (line structure kept),
so mentioning these in a comment or string is fine.

Stricter, for src/ and include/ only (code agents write; the hook loader may
use these legitimately):

- any #pragma except `once` and `pack` (no diagnostic or other overrides)
- lint/format suppressions in comments: NOLINT, clang-format off
- a malformed work-in-progress or equivalence marker. The forms are
  `// WBRE_WIP <mangled symbol>: <what differs>` (compiled, not counted) and
  `// WBRE_EQUIV <mangled symbol>: <what differs>` (verified behaviorally
  equivalent by tools/equiv.py)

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
    (re.compile(r"\[\[\s*(?:__)?gnu(?:__)?\s*::\s*(?:__)?(?:optimize|target)\b"), "[[gnu::optimize/target]]"),
]

# src/ and include/ only. STRICT_CODE runs on stripped text, STRICT_RAW on the
# raw text (the suppressions live in comments).
STRICT_CODE = [
    (re.compile(r"#\s*pragma\s+(?!once\b|pack\b)\w+"), "#pragma other than once/pack"),
]
STRICT_RAW = [
    (re.compile(r"\bNOLINT"), "NOLINT suppression"),
    (re.compile(r"clang-format\s+off"), "clang-format off"),
]
STRICT_DIRS = ("src", "include")
WIP_RE = re.compile(r"^[ \t]*//[ \t]*WBRE_WIP[ \t]+(_Z\w+|[A-Za-z_]\w*)[ \t]*:[ \t]*\S", re.MULTILINE)
WIP_ANY = re.compile(r"WBRE_WIP")
EQUIV_RE = re.compile(r"^[ \t]*//[ \t]*WBRE_EQUIV[ \t]+(_Z\w+|[A-Za-z_]\w*)[ \t]*:[ \t]*\S", re.MULTILINE)
EQUIV_ANY = re.compile(r"WBRE_EQUIV")


def wip_markers(text: str) -> set[str]:
    """Symbols named by well-formed `// WBRE_WIP <symbol>: <reason>` lines."""
    return set(WIP_RE.findall(text))


def equiv_markers(text: str) -> set[str]:
    """Symbols named by well-formed `// WBRE_EQUIV <symbol>: <reason>` lines."""
    return set(EQUIV_RE.findall(text))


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


def lint_text(text: str, strict: bool = False) -> list[tuple[int, str]]:
    """(line, message) findings. Joins backslash-continued lines first."""
    found = []
    clean = strip(text)
    passes = [(clean, RULES)]
    if strict:
        passes += [(clean, STRICT_CODE), (text, STRICT_RAW)]
    for body, rules in passes:
        for rx, msg in rules:
            for m in rx.finditer(body.replace("\\\n", "  ")):
                found.append((body.count("\n", 0, m.start()) + 1, msg))
    if strict:
        for rx_good, rx_any, tag in (
            (WIP_RE, WIP_ANY, "WBRE_WIP"),
            (EQUIV_RE, EQUIV_ANY, "WBRE_EQUIV"),
        ):
            good = {text.count("\n", 0, m.start()) for m in rx_good.finditer(text)}
            for m in rx_any.finditer(text):
                line = text.count("\n", 0, m.start())
                if line not in good:
                    found.append(
                        (line + 1, f"malformed marker: use `// {tag} <mangled symbol>: <what differs>`")
                    )
    return sorted(found)


def is_strict(path: Path) -> bool:
    try:
        rel = path.resolve().relative_to(wbre_config.ROOT)
    except ValueError:
        return False
    return rel.parts[:1] in [(d,) for d in STRICT_DIRS]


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
        for line, msg in lint_text(f.read_text(errors="replace"), strict=is_strict(f)):
            print(f"{f}:{line}: {msg}")
            bad += 1
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())

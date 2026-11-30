"""lint_src: banned constructs are found; comments/strings/look-alikes are not."""

import pytest

import lint_src

BANNED = [
    'asm("nop");',
    '__asm__ volatile("" ::: "memory");',
    "__asm { mov eax, 1 }",
    '#pragma GCC optimize("O0")',
    "  #  pragma   GCC push_options",
    "#pragma GCC pop_options",
    '#pragma GCC target("sse4.2")',
    'int f() __attribute__((optimize("O3")));',
    'int f() __attribute__((noinline, optimize("no-tree-vectorize")));',
    'int f() __attribute__ (( __target__ ("avx2")));',
    '#define X __attribute__((\\\n  optimize("O0")))',
]

ALLOWED = [
    '// asm("nop"); in a comment',
    '/* #pragma GCC optimize("O0") */',
    'const char *s = "asm __attribute__((optimize(1)))";',
    "char c = '\"'; int asmx = 1; int my_asm = 2;",
    '#pragma GCC diagnostic ignored "-Wunused"',
    "#pragma once",
    "int f() __attribute__((noinline, noreturn));",
    "int target(int); int optimize(int x) { return target(x); }",
]


@pytest.mark.parametrize("src", BANNED)
def test_banned(src):
    assert lint_src.lint_text(src), src


@pytest.mark.parametrize("src", ALLOWED)
def test_allowed(src):
    assert not lint_src.lint_text(src), src


def test_line_numbers_survive_stripping():
    src = '/* a\n b */\nconst char *s = "x";\n// c\nasm("nop");\n'
    assert lint_src.lint_text(src) == [(5, "inline assembly")]


def test_repo_sources_clean():
    assert lint_src.main([]) == 0

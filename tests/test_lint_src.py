"""lint_src: banned constructs are found; comments/strings/look-alikes are not."""

import pytest

import lint_src
import wbre_config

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
    '[[gnu::optimize("O0")]] int f();',
    '[[ __gnu__ :: target("avx2") ]] int f();',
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


@pytest.mark.parametrize(
    "src",
    [
        '#pragma GCC diagnostic ignored "-Wall"\n',
        "#pragma clang loop unroll(disable)\n",
        "int x; // NOLINT\n",
        "// clang-format off\n",
    ],
)
def test_strict_banned(src):
    assert lint_src.lint_text(src, strict=True), src
    assert not lint_src.lint_text(src), "strict rules must not apply outside src/include"


@pytest.mark.parametrize(
    "src",
    [
        "#pragma once\n",
        "#pragma pack(push, 1)\n",
        "__attribute__((noreturn)) void die();\n",
        "__attribute__((noinline)) int f();\n",
        "[[gnu::always_inline]] inline int f();\n",
        "__attribute__((unused, cold)) void g();\n",
        "int hot_path_count; int coldness;\n",
        "// the original inlines this\n",
    ],
)
def test_strict_allowed(src):
    assert not lint_src.lint_text(src, strict=True), src


def test_strict_dirs():
    assert lint_src.is_strict(wbre_config.ROOT / "src" / "rgl" / "x.cpp")
    assert lint_src.is_strict(wbre_config.ROOT / "include" / "x.h")
    assert not lint_src.is_strict(wbre_config.ROOT / "hook" / "wbre_loader.cpp")


def test_wip_markers():
    text = "// WBRE_WIP _ZN1A1fEv: loop order differs\n  //WBRE_WIP g : x\nint WBRE_WIPx;\n"
    assert lint_src.wip_markers(text) == {"_ZN1A1fEv", "g"}
    assert [line for line, _ in lint_src.lint_text(text, strict=True)] == [3]
    assert lint_src.lint_text("// WBRE_WIP _Z1fv\n", strict=True)  # no reason given
    assert not lint_src.lint_text("// WBRE_WIP _Z1fv\n", strict=False)


def test_equiv_markers():
    text = "// WBRE_EQUIV _ZN1A1fEv: reg alloc differs\n  //WBRE_EQUIV g : x\nint WBRE_EQUIVx;\n"
    assert lint_src.equiv_markers(text) == {"_ZN1A1fEv", "g"}
    assert [line for line, _ in lint_src.lint_text(text, strict=True)] == [3]
    assert lint_src.lint_text("// WBRE_EQUIV _Z1fv\n", strict=True)  # no reason given
    assert not lint_src.lint_text("// WBRE_EQUIV _Z1fv\n", strict=False)

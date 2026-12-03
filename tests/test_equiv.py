"""Self-test for tools/equiv.py (WBRE_EQUIV Unicorn behavioral equivalence checker).

Hermetic: compiles a C++ fixture with wbre-g++ into a non-PIE -rdynamic
executable (same shape as mb_warband_linux) and verifies that:
  1. Valid compiler/rewrite differences that FAIL byte-exact compare() PASS EQUIV:
     register allocation (-O1/-O3 vs -O2), branch polarity / cmov, switch vs if-else,
     tail-call vs call+ret, small inlined helper, stateful pointer mutation, virtual
     dispatch, and bool (i8) returns.
  2. Semantic bugs & reward-hack attempts are REJECTED as DIFF:
     wrong operator, off-by-one condition, wrong constant, wrong struct offset,
     dropped write, wrong callee, swapped call args, wrong .rodata string arg,
     wrong vtable slot, empty stub, and int->bool truncation.
  3. A ~900-byte stateful branching function verifies well under 500ms.
"""

from __future__ import annotations

import subprocess
from pathlib import Path

import pytest

import compare
import equiv
import wbre_config

GXX = str(wbre_config.ROOT / "tools" / "bin" / "wbre-g++")
FLAGS = ["-O2", "-std=c++11", "-fstack-protector-strong", "-D_FORTIFY_SOURCE=2"]

pytestmark = pytest.mark.skipif(
    wbre_config.toolchain_missing() is not None,
    reason=wbre_config.toolchain_missing() or "",
)

FIXTURE_CPP = r"""
#include <cstdint>

int ext_a(int x) __attribute__((noinline));
int ext_b(int x) __attribute__((noinline));
int ext_two(int a, int b) __attribute__((noinline));
void ext_log(const char *msg, int code) __attribute__((noinline));

int g_counter = 0;

int ext_a(int x) { return x * 3 + 1; }
int ext_b(int x) { return x * 5 - 2; }
int ext_two(int a, int b) { return a * 11 + b; }
void ext_log(const char *msg, int code) { g_counter += (msg ? (int)msg[0] : 0) + code; }

struct Base {
    virtual int v_first(int x) { return x + 1; }
    virtual int v_second(int x) { return x + 2; }
    virtual ~Base() {}
};

struct State {
    int hp;
    int max_hp;
    int armor;
    int flags;
    float speed;
    int *extra;
    Base *obj;
};

__attribute__((noinline)) static int small_clamp(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

// 1. Pure arithmetic + branching
int compute_score(int a, int b) {
#ifdef MUT_EMPTY
    (void)a; (void)b;
    return 0;
#elif defined(MUT_BOOL_TRUNC)
    int s = a + b + 7;
    return (s > 10) ? 1 : 0;
#else
#ifdef MUT_OP
    int s = a - b;
#elif defined(MUT_CONST)
    int s = a + b + 8;
#else
    int s = a + b + 7;
#endif
#ifdef MUT_OFFBYONE
    if (s >= 10) return s * 2;
#elif defined(REWRITE_BRANCH)
    int doubled = s * 2;
    int fallback = s - 3;
    return (s <= 10) ? fallback : doubled;
#else
    if (s > 10) return s * 2;
#endif
    return s - 3;
#endif
}

// 2. Switch vs if-else chain
int classify_code(int x) {
#ifdef REWRITE_IFELSE
    if (x == 0) return 100;
    if (x == 1) return 200;
    if (x == 2) return 350;
    if (x == 3) return 420;
    if (x == 4) return 510;
    if (x == 5) return 600;
    return -1;
#else
    switch (x) {
        case 0: return 100;
        case 1: return 200;
        case 2: return 350;
        case 3: return 420;
        case 4: return 510;
        case 5: return 600;
        default: return -1;
    }
#endif
}

// 3. Stateful pointer mutation + global write + small helper inlining
void apply_damage(State *st, int dmg) {
    if (!st) return;
#ifdef MUT_OFFSET
    int eff = dmg - st->flags;
#else
    int eff = dmg - st->armor;
#endif
#ifdef REWRITE_INLINE
    int clamped = (eff < 0) ? 0 : (eff > 100 ? 100 : eff);
#else
    int clamped = small_clamp(eff, 0, 100);
#endif
    st->hp -= clamped;
    if (st->hp < 0) st->hp = 0;
#ifndef MUT_DROP_WRITE
    if (st->extra) {
        *st->extra += clamped;
    }
    g_counter += 1;
#endif
}

// 4. External calls, argument order, .rodata string literal, tail-call vs call+ret
int dispatch_event(int kind, int a, int b) {
#ifdef MUT_CALLEE
    int r = ext_b(a);
#else
    int r = ext_a(a);
#endif
#ifdef MUT_STR
    ext_log("hello warbanD", kind);
#else
    ext_log("hello warband", kind);
#endif
#ifdef MUT_SWAP_ARGS
    int t = ext_two(b, r);
#else
    int t = ext_two(r, b);
#endif
#ifdef REWRITE_NOTAIL
    volatile int keep = t;
    return keep;
#else
    return t;
#endif
}

// 5. Virtual method dispatch
int invoke_virt(State *st, int x) {
    if (!st || !st->obj) return -1;
#ifdef MUT_VSLOT
    return st->obj->v_second(x);
#else
    return st->obj->v_first(x);
#endif
}

// 6. Bool (i8) return with mixed constant / setcc paths
bool check_valid(const State *st, int code) {
    if (!st) return false;
    if (code == 5) return true;
#ifdef REWRITE_BOOL
    int ok = (st->hp > 0 && st->armor == code) ? 1 : 0;
    return ok != 0;
#else
    return st->hp > 0 && st->armor == code;
#endif
}

// 7. Large (~900B) stateful branching function for speed benchmark
int big_update(State *st, int mode, int delta) {
    if (!st) return -1;
    int acc = 0;
    for (int i = 0; i < 4; ++i) {
        int m = (mode + i) & 7;
        if (m == 0) {
            acc += st->hp + delta;
            st->hp = small_clamp(st->hp + delta, 0, st->max_hp > 0 ? st->max_hp : 100);
        } else if (m == 1) {
            acc += st->armor * 3 - delta;
            if (st->flags & 1) {
                ext_log("flag_one", acc);
                acc += ext_a(st->armor);
            }
        } else if (m == 2) {
            st->speed += (delta > 0 ? 0.5f : -0.25f);
            if (st->speed > 10.0f) st->speed = 10.0f;
            if (st->speed < 0.0f) st->speed = 0.0f;
            acc += (int)(st->speed * 4.0f);
        } else if (m == 3) {
            if (st->extra) {
                int v = *st->extra;
                *st->extra = v + acc + delta;
                acc ^= v;
            } else {
                acc -= 7;
            }
        } else if (m == 4) {
            if (st->obj) {
                acc += st->obj->v_first(delta + i);
            }
            ext_log("step_four", i);
        } else if (m == 5) {
            int r = ext_two(st->hp, st->armor);
            if (r > 50) {
                st->flags |= 4;
                acc += r;
            } else {
                st->flags &= ~4;
                acc -= r;
            }
        } else if (m == 6) {
            acc += (st->flags & 2) ? (st->max_hp - st->hp) : (st->hp * 2);
            g_counter += (delta & 3);
        } else {
            if (st->hp < st->armor) {
                acc += ext_b(delta);
            } else {
                acc += ext_a(st->hp - st->armor);
            }
        }
    }
    return acc;
}

int main() { return 0; }
"""


def _compile(out_dir: Path, src: Path, name: str, extra_flags: list[str] | None = None) -> Path:
    obj = out_dir / f"{name}.o"
    cmd = [GXX, *FLAGS, *(extra_flags or []), "-c", src.name, "-o", obj.name]
    subprocess.run(cmd, cwd=out_dir, check=True)
    return obj


@pytest.fixture(scope="module")
def built(tmp_path_factory):
    d = tmp_path_factory.mktemp("equiv_test")
    src = d / "fixture.cpp"
    src.write_text(FIXTURE_CPP)
    base_o = _compile(d, src, "base")
    subprocess.run([GXX, "-rdynamic", base_o.name, "-o", "target"], cwd=d, check=True)
    tgt = compare.Target(d / "target")
    syms = equiv.SymIndex(tgt, data_dir=None)
    return d, src, tgt, syms


def _check(built, obj: Path, sym: str) -> equiv.EquivResult:
    _d, _src, tgt, syms = built
    loc = tgt.locate(sym)
    assert loc is not None, f"{sym} missing in target"
    fn = compare.ObjFile(obj).func(sym)
    return equiv.check_equiv(fn, tgt, *loc, syms=syms)


ALL_FUNCS = [
    "_Z13compute_scoreii",
    "_Z13classify_codei",
    "_Z12apply_damageP5Statei",
    "_Z14dispatch_eventiii",
    "_Z11invoke_virtP5Statei",
    "_Z11check_validPK5Statei",
    "_Z10big_updateP5Stateii",
]


@pytest.mark.parametrize("sym", ALL_FUNCS)
def test_identical_passes_equiv(built, sym):
    d, _src, _tgt, _syms = built
    res = _check(built, d / "base.o", sym)
    assert res.status == "EQUIV", equiv.render(res)


VALID_REWRITES = [
    ("opt_o1_compute", ["-O1"], "_Z13compute_scoreii"),
    ("opt_o1_state", ["-O1"], "_Z12apply_damageP5Statei"),
    ("opt_o1_big", ["-O1"], "_Z10big_updateP5Stateii"),
    ("opt_o3_compute", ["-O3"], "_Z13compute_scoreii"),
    ("branch_polarity", ["-DREWRITE_BRANCH"], "_Z13compute_scoreii"),
    ("switch_vs_ifelse", ["-DREWRITE_IFELSE"], "_Z13classify_codei"),
    ("inline_helper", ["-DREWRITE_INLINE"], "_Z12apply_damageP5Statei"),
    ("notail_call", ["-DREWRITE_NOTAIL"], "_Z14dispatch_eventiii"),
    ("bool_rewrite", ["-DREWRITE_BOOL"], "_Z11check_validPK5Statei"),
]


@pytest.mark.parametrize(("name", "flags", "sym"), VALID_REWRITES, ids=[x[0] for x in VALID_REWRITES])
def test_valid_compiler_diffs_pass_equiv(built, name, flags, sym):
    d, src, _tgt, _syms = built
    obj = _compile(d, src, f"ok_{name}", flags)
    res = _check(built, obj, sym)
    assert res.status == "EQUIV", equiv.render(res)


MUTATIONS = [
    ("wrong_op", ["-DMUT_OP"], "_Z13compute_scoreii"),
    ("wrong_const", ["-DMUT_CONST"], "_Z13compute_scoreii"),
    ("off_by_one", ["-DMUT_OFFBYONE"], "_Z13compute_scoreii"),
    ("empty_stub", ["-DMUT_EMPTY"], "_Z13compute_scoreii"),
    ("bool_trunc", ["-DMUT_BOOL_TRUNC"], "_Z13compute_scoreii"),
    ("wrong_offset", ["-DMUT_OFFSET"], "_Z12apply_damageP5Statei"),
    ("dropped_write", ["-DMUT_DROP_WRITE"], "_Z12apply_damageP5Statei"),
    ("wrong_callee", ["-DMUT_CALLEE"], "_Z14dispatch_eventiii"),
    ("wrong_string", ["-DMUT_STR"], "_Z14dispatch_eventiii"),
    ("swapped_args", ["-DMUT_SWAP_ARGS"], "_Z14dispatch_eventiii"),
    ("wrong_vslot", ["-DMUT_VSLOT"], "_Z11invoke_virtP5Statei"),
]


@pytest.mark.parametrize(("name", "flags", "sym"), MUTATIONS, ids=[x[0] for x in MUTATIONS])
def test_semantic_mutations_rejected(built, name, flags, sym):
    d, src, _tgt, _syms = built
    obj = _compile(d, src, f"bad_{name}", flags)
    res = _check(built, obj, sym)
    assert res.status == "DIFF", f"expected DIFF for {name}, got:\n{equiv.render(res)}"


def test_large_function_speed_budget(built):
    """A ~900-byte branching stateful function must verify in under 500ms."""
    d, src, tgt, _syms = built
    loc = tgt.locate("_Z10big_updateP5Stateii")
    assert loc is not None and loc[1] >= 500, f"expected large fixture function, got {loc}"
    obj = _compile(d, src, "speed_o1", ["-O1"])
    res = _check(built, obj, "_Z10big_updateP5Stateii")
    assert res.status == "EQUIV", equiv.render(res)
    assert res.elapsed_ms < 500.0, f"too slow: {res.elapsed_ms:.1f}ms (budget 500ms)"


def test_cli_exit_codes(built):
    d, src, _tgt, _syms = built
    target = str(d / "target")
    assert equiv.main([str(d / "base.o"), "_Z13compute_scoreii", "--target", target]) == 0
    bad = _compile(d, src, "cli_bad", ["-DMUT_OP"])
    assert equiv.main([str(bad), "_Z13compute_scoreii", "--target", target]) == 1

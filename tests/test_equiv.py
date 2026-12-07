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
from typing import Any, cast

import pytest

import compare
import equiv
import lint_src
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

// 8. Stack-passed argument (8th int arg lands on the stack)
int ext_many(int a, int b, int c, int d, int e, int f, int g, int h) __attribute__((noinline));
int ext_many(int a, int b, int c, int d, int e, int f, int g, int h) { return a + b + c + d + e + f + g + h; }
int stack_args(int x) {
#ifdef MUT_STACK_ARG
    return ext_many(x, 1, 2, 3, 4, 5, 6, (x & 1) ? 0 : 7);
#else
    return ext_many(x, 1, 2, 3, 4, 5, 6, (x & 1) ? 7 : 0);
#endif
}

// 9. printf-style varargs
void fmt_val(char *buf, int v) {
#ifdef MUT_VARARG
    __builtin_snprintf(buf, 64, "v=%d", v + 1);
#else
    __builtin_snprintf(buf, 64, "v=%d", v);
#endif
}

// 10. Stack-protected (canary epilogue) int return
void ext_fill(char *b, int n) __attribute__((noinline));
void ext_fill(char *b, int n) { b[0] = (char)n; }
int canary_ret(int x) {
    char b[64];
    ext_fill(b, x);
#ifdef MUT_CANARY_RET
    return x * 3 + 2;
#else
    return x * 3 + 1;
#endif
}

// 11. 12-byte float struct returned in xmm0:xmm1
struct V3 { float x, y, z; };
V3 make_v3(float a) {
#ifdef MUT_XMM1
    V3 v = {a, a * 2.0f, a * 4.0f};
#else
    V3 v = {a, a * 2.0f, a * 3.0f};
#endif
    return v;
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
    "_Z10stack_argsi",
    "_Z7fmt_valPci",
    "_Z10canary_reti",
    "_Z7make_v3f",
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
    ("stack_arg", ["-DMUT_STACK_ARG"], "_Z10stack_argsi"),
    ("vararg", ["-DMUT_VARARG"], "_Z7fmt_valPci"),
    ("canary_ret", ["-DMUT_CANARY_RET"], "_Z10canary_reti"),
    ("xmm1_ret", ["-DMUT_XMM1"], "_Z7make_v3f"),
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


def test_fresh_random_seed_and_reproduction(built):
    d, src, tgt, syms = built
    loc = tgt.locate("_Z13compute_scoreii")
    assert loc is not None
    fn = compare.ObjFile(d / "base.o").func("_Z13compute_scoreii")
    r1 = equiv.check_equiv(fn, tgt, *loc, syms=syms, seeds_file=None)
    r2 = equiv.check_equiv(fn, tgt, *loc, syms=syms, seeds_file=None)
    assert r1.status == "EQUIV" and r2.status == "EQUIV"
    assert r1.seed_base != r2.seed_base, "expected fresh random seed_base per run"
    assert f"seed={r1.seed_base:#x}" in equiv.render(r1)

    # Explicit --seed reproduces a failing run deterministically with the exact same seed_base
    bad = _compile(d, src, "seed_bad", ["-DMUT_OP"])
    fn_bad = compare.ObjFile(bad).func("_Z13compute_scoreii")
    r_bad = equiv.check_equiv(fn_bad, tgt, *loc, syms=syms, seed_base=0xDEADBEEF1234, seeds_file=None)
    assert r_bad.status == "DIFF" and r_bad.seed_base == 0xDEADBEEF1234
    assert (
        equiv.main(
            [str(bad), "_Z13compute_scoreii", "--target", str(d / "target"), "--seed", "0xdeadbeef1234"]
        )
        == 1
    )


def test_regression_seed_pinning_and_replay(built, tmp_path):
    d, src, tgt, syms = built
    seeds_path = tmp_path / "equiv_seeds.json"
    pinned_seed = 0xCAFEBABE5678
    equiv.record_regression_seed("_Z13compute_scoreii", pinned_seed, seeds_path)
    equiv.record_regression_seed("_Z13compute_scoreii", pinned_seed, seeds_path)  # idempotent
    loaded = equiv.load_regression_seeds(seeds_path)
    assert loaded == {"_Z13compute_scoreii": [pinned_seed]}

    # Replaying on a broken object must fail immediately on the pinned regression seed!
    bad = _compile(d, src, "pin_bad", ["-DMUT_OP"])
    loc = tgt.locate("_Z13compute_scoreii")
    assert loc is not None
    r = equiv.check_equiv(
        compare.ObjFile(bad).func("_Z13compute_scoreii"), tgt, *loc, syms=syms, seeds_file=seeds_path
    )
    assert r.status == "DIFF"
    assert r.seed_base == pinned_seed


def test_demote_equiv_marker_rewrites_cleanly(tmp_path):
    src = tmp_path / "sample.cpp"
    src.write_text(
        "// WBRE_EQUIV _Z3foov: register order differs\n"
        "void foo() {}\n"
        "// WBRE_EQUIV _Z3barv: layout differs\n"
        "void bar() {}\n"
    )
    changed = equiv.demote_equiv_marker(src, "_Z3foov", 0x1234ABCD, "run #7: return differs\nextra line")
    assert changed is True
    text = src.read_text()
    assert lint_src.equiv_markers(text) == {"_Z3barv"}
    assert lint_src.wip_markers(text) == {"_Z3foov"}
    assert "[demoted seed=0x1234abcd: run #7: return differs]" in text
    assert not lint_src.lint_text(text, strict=True)
    # Demoting an absent symbol is a no-op
    assert equiv.demote_equiv_marker(src, "_Z3foov", 0x1, "x") is False


def test_fault_calls_compare_uses_calls_equal():
    class _FakeTarget:
        def name_at(self, addr: int) -> str:
            return f"sub_{addr:x}"

    def _tr(calls):
        return equiv.RunTrace(
            stop="fault:0xdead",
            ret_val=0,
            calls=calls,
            dirty_pages={},
            callee_saved=(),
            blocks=set(),
            reads=[],
        )

    tgt = cast(Any, _FakeTarget())
    case = equiv._Case(
        seed=1, mode="rand", use_real_data=True, regs={}, mem_ov={}, call_ret_ov={}, label="m4:test"
    )
    # Identical arg values with different __unk__ written-arg masks must match before a shared fault
    tr_t = _tr([(0x1000, ("__unk__", frozenset({0, 4}), (0x30000000, 0, 0, 0, 0x3F800000)))])
    tr_o = _tr([(0x1000, ("__unk__", frozenset({0}), (0x30000000, 0, 0, 0, 0x3F800000)))])
    assert equiv._compare_traces(0, case, tr_t, tr_o, tgt, "void") is None

    # Differing arg0 on a shared fault must still be caught with diagnostic detail
    tr_bad = _tr([(0x1000, ("__unk__", frozenset({0}), (0x30000008, 0, 0, 0, 0x3F800000)))])
    diff = equiv._compare_traces(0, case, tr_t, tr_bad, tgt, "void")
    assert diff is not None and "before fault differs" in diff


def test_libm_c_sigs_use_xmm_regs():
    sqrtf_specs = equiv.parse_arg_specs(None, "sqrtf")
    assert sqrtf_specs == [equiv.ArgSpec("f32", equiv.XMM_ARGS[0], is_cstr=False)]

    atan2f_specs = equiv.parse_arg_specs(None, "atan2f")
    assert atan2f_specs == [
        equiv.ArgSpec("f32", equiv.XMM_ARGS[0], is_cstr=False),
        equiv.ArgSpec("f32", equiv.XMM_ARGS[1], is_cstr=False),
    ]

    sincosf_specs = equiv.parse_arg_specs(None, "sincosf")
    assert sincosf_specs == [
        equiv.ArgSpec("f32", equiv.XMM_ARGS[0], is_cstr=False),
        equiv.ArgSpec("ptr", equiv.GPR_ARGS[0], is_cstr=False),
        equiv.ArgSpec("ptr", equiv.GPR_ARGS[1], is_cstr=False),
    ]


def test_uninit_padding_memory_write_poison_check():
    class _FakeTarget:
        def name_at(self, addr: int) -> str:
            return f"sub_{addr:x}"

    def _tr(page_bytes: bytes, stop: str = "ret"):
        return equiv.RunTrace(
            stop=stop,
            ret_val=0,
            calls=[],
            dirty_pages={0x30000000: page_bytes},
            callee_saved=(),
            blocks=set(),
            reads=[],
        )

    tgt = cast(Any, _FakeTarget())
    case = equiv._Case(
        seed=1, mode="rand", use_real_data=True, regs={}, mem_ov={}, call_ret_ov={}, label="uninit"
    )
    base = bytearray(equiv.PAGE)
    base[0:12] = b"\x00\x00\x80\x3f" * 3  # defined x, y, z = 1.0f
    base[12:16] = b"\x00\x00\x00\x00"  # uninitialized w in target (normal run)

    poison = bytearray(base)
    poison[12:16] = b"\xa5\xa5\xa5\xa5"  # target w changes under poison -> proven uninit!

    ours_diff_w = bytearray(base)
    ours_diff_w[12:16] = b"\x00\x00\xfe\xca"  # ours wrote different junk to w

    # Without poison, diff is reported; with poison proving w is uninit in target, it passes!
    assert equiv._compare_traces(0, case, _tr(bytes(base)), _tr(bytes(ours_diff_w)), tgt, "void") is not None
    assert (
        equiv._compare_traces(
            0, case, _tr(bytes(base)), _tr(bytes(ours_diff_w)), tgt, "void", target_poison=_tr(bytes(poison))
        )
        is None
    )

    # A real bug in defined lane z (bytes 8..11) must STILL be caught even with target_poison!
    ours_bad_z = bytearray(ours_diff_w)
    ours_bad_z[8:12] = b"\x00\x00\x00\x40"  # wrong z = 2.0f (first differing byte is 0x3000000a)
    diff = equiv._compare_traces(
        0, case, _tr(bytes(base)), _tr(bytes(ours_bad_z)), tgt, "void", target_poison=_tr(bytes(poison))
    )
    assert diff is not None and "memory write differs at 0x3000000a" in diff

    # If poison run diverged (e.g. different stop), do not mask the diff
    diff_div = equiv._compare_traces(
        0,
        case,
        _tr(bytes(base)),
        _tr(bytes(ours_diff_w)),
        tgt,
        "void",
        target_poison=_tr(bytes(poison), stop="fault:0x0"),
    )
    assert diff_div is not None and "memory write differs" in diff_div


def test_uninit_vec_w_lane_end_to_end(built):
    d, _, _, _ = built
    vec_src = d / "vec_pad.cpp"
    vec_src.write_text(
        r"""
struct Vec4 {
    union {
        struct { float x, y, z, w; };
        float v[4];
    };
};
struct Frame4 {
    Vec4 s, f, u, o;
};
static inline Vec4 xform_v(const Frame4 &m, const Vec4 &p) {
    Vec4 r;
    r.z = m.s.z * p.x + m.f.z * p.y + m.u.z * p.z + m.o.z;
    r.y = m.s.y * p.x + m.f.y * p.y + m.u.y * p.z + m.o.y;
    r.x = m.s.x * p.x + m.f.x * p.y + m.u.x * p.z + m.o.x;
#ifdef OURS_DIFF_W
    r.w = 123.456f;
#elif defined(OURS_BAD_Z)
    r.z = 0.0f;
#endif
    return r;
}
void write_frame(int n, const Frame4 *a, const Frame4 *b, Frame4 *out) {
    if (n > 8) n = 8;
    for (int i = 0; i < n; i++) {
        Frame4 r;
        r.o = xform_v(a[i], b[i].o);
        r.s = xform_v(a[i], b[i].s);
        r.f = xform_v(a[i], b[i].f);
        r.u = xform_v(a[i], b[i].u);
        out[i] = r;
    }
}
int main() { return 0; }
"""
    )
    base_o = _compile(d, vec_src, "vec_base")
    subprocess.run([GXX, "-rdynamic", base_o.name, "-o", "vec_target"], cwd=d, check=True)
    tgt = compare.Target(d / "vec_target")
    syms = equiv.SymIndex(tgt, data_dir=None)
    sym = "_Z11write_frameiPK6Frame4S1_PS_"
    loc = tgt.locate(sym)
    assert loc is not None

    # Setting w = 123.456f while target leaves w uninitialized must pass EQUIV
    obj_ok = _compile(d, vec_src, "vec_ok", ["-DOURS_DIFF_W"])
    r_ok = equiv.check_equiv(
        compare.ObjFile(obj_ok).func(sym), tgt, *loc, syms=syms, seed_base=1, seeds_file=None
    )
    assert r_ok.status == "EQUIV", equiv.render(r_ok)

    # Corrupting defined lane z must still be caught as DIFF
    obj_bad = _compile(d, vec_src, "vec_bad", ["-DOURS_BAD_Z"])
    r_bad = equiv.check_equiv(
        compare.ObjFile(obj_bad).func(sym), tgt, *loc, syms=syms, seed_base=1, seeds_file=None
    )
    assert r_bad.status == "DIFF"


def test_ours_regions_avoid_small_mode_collision_and_track_static_writes(built):
    # OURS_CODE_BASE / OURS_DATA_BASE / FS_BASE must stay outside [OBS_LO, OBS_HI],
    # fit within signed 32-bit addresses (< 2GB), and avoid round byte-shifted small ints
    # like 0x1000_0000 (0x10 << 24) that unaligned "small"-mode pointer reads produce.
    for base in (equiv.OURS_CODE_BASE, equiv.OURS_DATA_BASE, equiv.FS_BASE):
        assert base >= equiv.OBS_HI
        assert base < equiv.RET_ADDR < 0x8000_0000
        assert (base & 0x00FF_0000) != 0  # non-zero byte 2 cannot be assembled by +1 shift of small ints

    d, _, _, _ = built
    src = d / "addr_region.cpp"
    src.write_text(
        r"""
#include <stdint.h>
struct Node {
    uint64_t next;
    int val;
};
int chase_0x10000000(int flag) {
    // Explicit dereference of 0x1000_0000 (previously collided with OURS_CODE_BASE's 0xCC padding!)
    volatile uint64_t *p = (volatile uint64_t *)(uintptr_t)0x10000000ULL;
    uint64_t v = *p;
#ifdef STRAY_STATIC_WRITE
    static volatile int local_leak = 0;
    local_leak = flag + (int)v;
#endif
    return (int)(v ^ (uint64_t)flag);
}
int main() { return 0; }
"""
    )
    base_o = _compile(d, src, "addr_base")
    subprocess.run([GXX, "-rdynamic", base_o.name, "-o", "addr_target"], cwd=d, check=True)
    tgt = compare.Target(d / "addr_target")
    syms = equiv.SymIndex(tgt, data_dir=None)
    sym = "_Z16chase_0x10000000i"
    loc = tgt.locate(sym)
    assert loc is not None

    # Identical dereference of 0x1000_0000 must pass EQUIV (not read ours's 0xCC .text padding)
    obj_ok = _compile(d, src, "addr_ok")
    r_ok = equiv.check_equiv(
        compare.ObjFile(obj_ok).func(sym), tgt, *loc, syms=syms, seed_base=1, seeds_file=None
    )
    assert r_ok.status == "EQUIV", equiv.render(r_ok)

    # A stray write to a TU-local static in OURS_DATA_BASE must still be caught as DIFF
    obj_bad = _compile(d, src, "addr_bad", ["-DSTRAY_STATIC_WRITE"])
    r_bad = equiv.check_equiv(
        compare.ObjFile(obj_bad).func(sym), tgt, *loc, syms=syms, seed_base=1, seeds_file=None
    )
    assert r_bad.status == "DIFF", equiv.render(r_bad)


def test_demote_equiv_marker_handles_backslashes(tmp_path):
    src = tmp_path / "foo.cpp"
    src.write_text("// WBRE_EQUIV _Z3foov: minor diff\nvoid foo() {}\n")
    detail = r"run #3: mem write differs: target=b'\x00\x01\x02' vs ours=b'\x03\1\g<1>'"
    assert equiv.demote_equiv_marker(src, "_Z3foov", 0x1234, detail)
    out = src.read_text()
    assert out.startswith("// WBRE_WIP _Z3foov: minor diff [demoted seed=0x1234: ")
    assert r"b'\x00\x01\x02'" in out
    assert r"\1\g<1>" in out


def test_large_stack_frame_reset_between_runs(built):
    """A function with a >8KB stack frame (like Operation::run's 68KB frame) must not leak
    stale stack bytes from earlier runs into later runs."""
    d, _, _, _ = built
    src = d / "big_frame.cpp"
    src.write_text(
        r"""
extern "C" void sink_out(int *p);
int big_frame(int x) {
    volatile char pad[0x10000];
    int out;
    pad[0] = (char)x;
    sink_out(&out);
    return out + (int)pad[0];
}
int small_frame(int x) {
    int out;
    sink_out(&out);
    return out + (char)x;
}
extern "C" __attribute__((noinline)) void sink_out(int *p) { *p = 7; }
int main() { return 0; }
"""
    )
    base_o = _compile(d, src, "bf_base")
    subprocess.run([GXX, "-rdynamic", base_o.name, "-o", "bf_target"], cwd=d, check=True)
    tgt = compare.Target(d / "bf_target")
    syms = equiv.SymIndex(tgt, data_dir=None)
    loc = tgt.locate("_Z9big_framei")
    assert loc is not None

    # Compare target's 64KB-frame big_frame against an identically-behaving small-frame version:
    # previously, `out` in target lived below STACK_TOP - 2*PAGE, so stub writes from run #1
    # leaked into run #2's call arguments while ours reset cleanly to 0 -> false DIFF.
    ours_src = d / "bf_ours.cpp"
    ours_src.write_text(
        r"""
extern "C" void sink_out(int *p);
int big_frame(int x) {
    int out;
    sink_out(&out);
    return out + (char)x;
}
"""
    )
    ours_o = _compile(d, ours_src, "bf_ours")
    r = equiv.check_equiv(
        compare.ObjFile(ours_o).func("_Z9big_framei"), tgt, *loc, syms=syms, seed_base=1, seeds_file=None
    )
    assert r.status == "EQUIV", equiv.render(r)


def test_op_slice_ignores_nested_switch_cases(tmp_path):
    import op_slice

    ops_dir = tmp_path / "src" / "game" / "ops"
    ops_dir.mkdir(parents=True)
    (ops_dir / "ops_test.inc").write_text(
        """
case 100:
{
    switch (x)
    {
    case 0:
    case 1:
    case 35:
        break;
    }
    break;
}
case 200:
    break;
"""
    )
    found = op_slice.implemented_opcodes(tmp_path)
    assert sorted(found) == [100, 200]

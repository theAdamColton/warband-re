"""Comparator self-test: accepts identical code and rejects each class
of difference (bytes, call target, string, constant, jump table).

Hermetic: builds tests/fixtures/compare/sample.cpp with the toolchain image into a
non-PIE -rdynamic executable (same shape as the game) and compares against it.
"""

import subprocess
from pathlib import Path

import pytest

import compare
import wbre_config

SRC = wbre_config.ROOT / "tests" / "fixtures" / "compare" / "sample.cpp"
GXX = str(wbre_config.ROOT / "tools" / "bin" / "wbre-g++")
FLAGS = ["-O2", "-fstack-protector-strong", "-D_FORTIFY_SOURCE=2"]
FUNCS = [
    "_Z8leaf_addii",
    "_Z8call_onei",
    "_Z3sayv",
    "_Z6scaledd",
    "_Z4bumpv",
    "_Z6lookupj",
    "_Z4picki",
    "_Z9copy_namePc",
]


pytestmark = pytest.mark.skipif(
    wbre_config.toolchain_missing() is not None, reason=wbre_config.toolchain_missing() or ""
)


def _cc(out_dir: Path, name: str, *defines: str) -> Path:
    obj = out_dir / f"{name}.o"
    subprocess.run([GXX, *FLAGS, *defines, "-c", str(SRC), "-o", obj.name], cwd=out_dir, check=True)
    return obj


@pytest.fixture(scope="module")
def built(tmp_path_factory):
    d = tmp_path_factory.mktemp("compare")
    obj = _cc(d, "base")
    subprocess.run([GXX, "-rdynamic", obj.name, "-o", "target"], cwd=d, check=True)
    return d, compare.Target(d / "target")


def _run(tgt: compare.Target, obj: Path, sym: str) -> compare.Result:
    loc = tgt.locate(sym)
    assert loc, sym
    return compare.compare(compare.ObjFile(obj).func(sym), tgt, *loc)


@pytest.mark.parametrize("sym", FUNCS)
def test_identical_code_matches(built, sym):
    d, tgt = built
    res = _run(tgt, d / "base.o", sym)
    assert res.status == "MATCH", compare.render(res)
    assert not res.assumptions, res.assumptions  # everything named or content-checked


MUTATIONS = [
    # (name, defines, symbol, expected problem text)
    ("imm", ["-DK=8"], "_Z8leaf_addii", "differ outside relocations"),
    ("call", ["-DCALLEE=helper_b"], "_Z8call_onei", "_Z8helper_ai"),
    ("string", ['-DMSG="hello warbanD"'], "_Z3sayv", "string at .rodata"),
    ("double", ["-DSCALE=2.5"], "_Z6scaledd", "data at .rodata"),
]


@pytest.mark.parametrize(("name", "defines", "sym", "expect"), MUTATIONS, ids=[m[0] for m in MUTATIONS])
def test_mutation_rejected(built, name, defines, sym, expect):
    d, tgt = built
    res = _run(tgt, _cc(d, name, *defines), sym)
    assert res.status == "MISMATCH"
    assert any(expect in p for p in res.problems), compare.render(res)


def test_wrong_call_reports_both_sides(built):
    """Same instruction bytes, different callee: only resolving catches it."""
    d, tgt = built
    obj = d / "call.o" if (d / "call.o").exists() else _cc(d, "call", "-DCALLEE=helper_b")
    res = _run(tgt, obj, "_Z8call_onei")
    assert not any("differ outside relocations" in p for p in res.problems)
    assert any("ours _Z8helper_bi" in p and "target _Z8helper_ai" in p for p in res.problems), res.problems


def test_jump_table_entry_resolved(built, tmp_path):
    """Corrupt one jump-table entry in a copy of the target: must fail."""
    d, tgt = built
    obj = compare.ObjFile(d / "base.o")
    fn = obj.func("_Z4picki")
    addr, size = tgt.locate("_Z4picki")
    first = compare.compare(fn, tgt, addr, size)
    assert first.status == "MATCH"
    # find the table: the .rodata reloc in pick, resolved in the target
    table = next(
        r
        for r in fn.relocs
        if r["sym"]["st_info"]["type"] == "STT_SECTION" and "rodata" in obj.secs[r["sym"]["st_shndx"]].name
    )
    word = int.from_bytes(tgt.img.read(addr + table["offset"], 4), "little", signed=True)
    table_addr = word  # absolute (R_X86_64_32S) in non-PIE code
    sec = tgt.img.section_of(table_addr)
    file_off = sec["sh_offset"] + (table_addr - sec["sh_addr"])
    # The code loads the table with a 4-byte R_X86_64_32S, but each entry is an
    # 8-byte R_X86_64_64 pointer (.quad .L<case>): corrupt exactly one entry.
    blob = bytearray((d / "target").read_bytes())
    entry = int.from_bytes(blob[file_off : file_off + 8], "little")
    blob[file_off : file_off + 8] = (entry + 1).to_bytes(8, "little")
    bad = tmp_path / "target_bad"
    bad.write_bytes(blob)
    res = compare.compare(fn, compare.Target(bad), addr, size)
    assert res.status == "MISMATCH"
    assert any("own-section ref" in p for p in res.problems), compare.render(res)


def test_cli_exit_codes(built):
    d, _ = built
    assert compare.main([str(d / "base.o"), "_Z4bumpv", "--target", str(d / "target")]) == 0
    imm = d / "imm.o" if (d / "imm.o").exists() else _cc(d, "imm", "-DK=8")
    assert compare.main([str(imm), "_Z8leaf_addii", "--target", str(d / "target")]) == 1


# ---------------------------------------------------------------- real binary
REAL = wbre_config.ROOT / "tests" / "fixtures" / "compare" / "real_leaves.cpp"
# Flags differ per TU in the original: the rgl/mbnet code never turns calls
# into tail jumps, while e.g. refresh_video_memory_Imp does (see tools/flags.py).
REAL_CASES = [
    ("_Z27d3d_blend_op_to_gl_blend_op11_D3DBLENDOP", []),  # .rodata lookup table
    ("_Z21d3d_blend_to_gl_blend9_D3DBLEND", []),  # .rodata lookup table
    ("_Z22change_fullscreen_sizev", []),  # two named globals
    ("_Z31get_available_screen_sizes_listb", []),  # sret, empty vector
    ("_Z23mbnet_socket_create_tcpPK12MBNetAddress", ["-fno-optimize-sibling-calls"]),  # PLT call
    ("_Z17rgl_get_thread_idv", ["-fno-optimize-sibling-calls"]),  # PLT call
]


def _real_target():
    try:
        return wbre_config.require_target(wbre_config.load())
    except SystemExit:
        return None


@pytest.fixture(scope="module")
def real(tmp_path_factory):
    binary = _real_target()
    if binary is None:
        pytest.skip("pinned game binary not available")
    d = tmp_path_factory.mktemp("i5real")
    objs = {}
    for extra in {tuple(f) for _, f in REAL_CASES}:
        name = "real" + "".join(extra).replace("-", "_")
        subprocess.run([GXX, *FLAGS, *extra, "-c", str(REAL), "-o", f"{name}.o"], cwd=d, check=True)
        objs[extra] = compare.ObjFile(d / f"{name}.o")
    return objs, compare.Target(binary)


@pytest.mark.parametrize(("sym", "extra"), REAL_CASES, ids=[c[0] for c in REAL_CASES])
def test_real_leaf_matches(real, sym, extra):
    objs, tgt = real
    res = compare.compare(objs[tuple(extra)].func(sym), tgt, *tgt.locate(sym))
    assert res.status == "MATCH", compare.render(res)


def test_real_sibcall_flag_matters(real):
    """Without -fno-optimize-sibling-calls the PLT-call leaves must NOT match."""
    objs, tgt = real
    sym = "_Z17rgl_get_thread_idv"
    res = compare.compare(objs[()].func(sym), tgt, *tgt.locate(sym))
    assert res.status == "MISMATCH"


def test_sized_object_compared_whole(built, tmp_path):
    """lookup() reads the 32-byte static table: the last element must count too."""
    d, tgt = built
    obj = compare.ObjFile(d / "base.o")
    fn = obj.func("_Z6lookupj")
    addr, size = tgt.locate("_Z6lookupj")
    ref = next(r for r in fn.relocs if r["sym"]["st_info"]["type"] in ("STT_SECTION", "STT_OBJECT"))
    shndx = ref["sym"]["st_shndx"]
    start = ref["sym"]["st_value"] + ref["addend"]
    assert obj.object_end(shndx, start) == start + 32
    # corrupt table[7] in a copy of the target
    table = int.from_bytes(tgt.img.read(addr + ref["offset"], 4), "little", signed=True)
    sec = tgt.img.section_of(table)
    file_off = sec["sh_offset"] + (table - sec["sh_addr"]) + 28
    blob = bytearray((d / "target").read_bytes())
    blob[file_off] ^= 0xFF
    bad = tmp_path / "target_bad"
    bad.write_bytes(blob)
    res = compare.compare(fn, compare.Target(bad), addr, size)
    assert res.status == "MISMATCH", compare.render(res)


# ----------------------------------------------------------- assert tolerance
ASSERT_SRC = SRC.with_name("asserts.cpp")
ASSERT_SYM = "_Z7checkedi"


@pytest.fixture(scope="module")
def asserts(tmp_path_factory):
    d = tmp_path_factory.mktemp("i5_assert")

    def cc(name, *defines):
        subprocess.run([GXX, *FLAGS, *defines, "-c", str(ASSERT_SRC), "-o", f"{name}.o"], cwd=d, check=True)
        return d / f"{name}.o"

    subprocess.run([GXX, "-rdynamic", cc("base").name, "-o", "target"], cwd=d, check=True)
    objs = {v: cc(v, f"-D{v}") for v in ("SHIFT", "FILE_ALT", "ALT_EXPR")}
    objs["base"] = d / "base.o"
    return objs, compare.Target(d / "target")


def _cmp(asserts, variant, strict=False):
    objs, tgt = asserts
    loc = tgt.locate(ASSERT_SYM)
    assert loc
    return compare.compare(compare.ObjFile(objs[variant]).func(ASSERT_SYM), tgt, *loc, strict=strict)


@pytest.mark.parametrize(
    ("variant", "flags"),
    [("base", []), ("SHIFT", ["ASSERT_LINE"]), ("FILE_ALT", ["ASSERT_FILE"])],
)
def test_assert_tolerated(asserts, variant, flags):
    res = _cmp(asserts, variant)
    assert res.status == "MATCH", compare.render(res)
    assert res.flags == flags


@pytest.mark.parametrize("variant", ["SHIFT", "FILE_ALT"])
def test_assert_strict_rejects(asserts, variant):
    res = _cmp(asserts, variant, strict=True)
    assert res.status == "MISMATCH" and not res.flags


def test_assert_expr_must_match(asserts):
    res = _cmp(asserts, "ALT_EXPR")
    assert res.status == "MISMATCH"
    assert any("string at .rodata" in p for p in res.problems), compare.render(res)


@pytest.mark.parametrize("sym", ["_Z7reserveP3Bufj", "_Z4pushP3Bufc", "_Z11use_twice_ai", "_Z11use_twice_bi"])
def test_same_section_calls_match(built, sym):
    """Calls/jumps to a .part clone or static in the same section carry no relocation."""
    d, tgt = built
    res = _run(tgt, d / "base.o", sym)
    assert res.status == "MATCH", compare.render(res)


def test_same_section_clone_body_compared(built):
    d, tgt = built
    res = _run(tgt, _cc(d, "grow", "-DGROW=3"), "_Z7reserveP3Bufj")
    assert res.status == "MISMATCH"
    assert any("reserveP3Bufj.part" in p for p in res.problems), compare.render(res)


def test_same_section_static_body_compared(built, tmp_path):
    """Defined static helpers (non-clone STB_LOCAL) called by a function must match
    byte-for-byte in both unstripped targets and stripped targets like the game binary."""
    d, tgt = built
    base_obj = compare.ObjFile(d / "base.o")
    local_syms = [
        s.name for s in base_obj.syms if "local_mul" in s.name and s["st_info"]["type"] == "STT_FUNC"
    ]
    assert local_syms and all(not compare._is_clone(n) for n in local_syms), local_syms
    assert _run(tgt, d / "base.o", "_Z9use_locali").status == "MATCH"

    mut = _cc(d, "static_k", "-DSTATIC_K=5")
    # Unstripped target: _ZL9local_muli is in .symtab, body still checked.
    res = _run(tgt, mut, "_Z9use_locali")
    assert res.status == "MISMATCH", compare.render(res)
    assert any("local_mul" in p for p in res.problems), compare.render(res)
    # Stripped target (matches mb_warband_linux: .dynsym only, no static symbol).
    stripped = tmp_path / "target_stripped"
    stripped.write_bytes((d / "target").read_bytes())
    subprocess.run(["strip", "--strip-all", str(stripped)], check=True)
    stgt = compare.Target(stripped)
    assert all(n not in stgt.by_name for n in local_syms)
    assert _run(stgt, d / "base.o", "_Z9use_locali").status == "MATCH"
    sres = _run(stgt, mut, "_Z9use_locali")
    assert sres.status == "MISMATCH", compare.render(sres)
    assert any("local_mul" in p for p in sres.problems), compare.render(sres)

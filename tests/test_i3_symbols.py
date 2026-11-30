"""I3 checks on build/units.json and build/symbols.db.

Run `uv run tools/symbols.py` first; these tests read its output.
"""

import json
import sqlite3

import pytest
from capstone import CS_ARCH_X86, CS_MODE_64, Cs

import symbols
import wbre_config

BUILD = wbre_config.ROOT / "build"
CATEGORIES = {"game", "havok", "std", "static_init", "crt", "plt", "unknown"}


@pytest.fixture(scope="module")
def units():
    p = BUILD / "units.json"
    if not p.exists():
        pytest.skip("build/units.json missing: run `uv run tools/symbols.py`")
    return json.loads(p.read_text())


@pytest.fixture(scope="module")
def db():
    p = BUILD / "symbols.db"
    if not p.exists():
        pytest.skip("build/symbols.db missing: run `uv run tools/symbols.py`")
    con = sqlite3.connect(p)
    yield con
    con.close()


def test_generated_for_pinned_binary(units):
    cfg = wbre_config.load()
    assert units["target"]["sha256"] == cfg["target"]["client"]["sha256"]


def test_no_overlaps_no_gaps(units):
    """Every .text byte belongs to exactly one function or to padding."""
    s = units["stats"]
    assert s["overlaps"] == 0
    assert s["gaps"] == 0, f"{s['gaps']} unexplained gaps ({s['gap_bytes']} bytes)"


def test_every_function_classified(units):
    for u in units["functions"]:
        assert u["category"] in CATEGORIES, u


def test_every_exported_function_is_a_unit(units, db):
    starts = {int(u["addr"], 16) for u in units["functions"]}
    rows = db.execute(
        "SELECT addr, name FROM symbols WHERE type='func' AND (section='.text' OR section LIKE '.text_init%')"
    ).fetchall()
    missing = [(hex(a), n) for a, n in rows if a not in starts]
    assert not missing, missing[:10]


def test_main_found(units):
    assert any(u["symbol"] == "main" for u in units["functions"])


def test_hookability_consistent(units):
    for u in units["functions"]:
        assert u["hookable"] == (not u["unhookable_reasons"]), u
        if u["size"] < 5:
            assert "too_small" in u["unhookable_reasons"]


def _binary_available() -> bool:
    try:
        wbre_config.require_target(wbre_config.load())
    except SystemExit:
        return False
    return True


@pytest.mark.skipif(not _binary_available(), reason="pinned game binary not available")
def test_deterministic(units, tmp_path):
    symbols.main(["--out", str(tmp_path)])
    again = json.loads((tmp_path / "units.json").read_text())
    assert again == units


CS = Cs(CS_ARCH_X86, CS_MODE_64)


def test_start_args_mov_imm():
    # mov r8, imm32 ; mov rcx, imm32 ; mov rdi, imm32 (this binary's layout)
    code = bytes.fromhex("49c7c01000000048c7c12000000048c7c790f59d00")
    got = {reg: t for _, t, reg in symbols.start_args(CS, code, 0x1000)}
    assert got == {"r8": 0x10, "rcx": 0x20, "rdi": 0x9DF590}


def test_start_args_lea_rip():
    # lea rdi, [rip+0x100] at 0x1000, 7 bytes -> 0x1107
    code = bytes.fromhex("488d3d00010000")
    assert symbols.start_args(CS, code, 0x1000) == [(0x1000, 0x1107, "rdi")]


@pytest.mark.parametrize("hexcode", ["90", "6690", "0f1f00", "660f1f440000", "cc"])
def test_padding_nops(hexcode):
    assert symbols.is_padding(CS, bytes.fromhex(hexcode), 0x1000)


def test_padding_rejects_real_xchg():
    assert not symbols.is_padding(CS, bytes.fromhex("4891"), 0x1000)  # xchg rax, rcx

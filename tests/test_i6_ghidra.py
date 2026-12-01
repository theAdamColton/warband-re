"""I6 checks on build/ghidra/export (run `uv run --group ghidra tools/ghidra_export.py` first)."""

import json
import re

import pytest

import ghidra_export
import wbre_config

BUILD = wbre_config.ROOT / "build"
FUN_RE = re.compile(r"\bFUN_([0-9a-f]{8})\b")


@pytest.fixture(scope="module")
def units():
    p = BUILD / "units.json"
    if not p.exists():
        pytest.skip("build/units.json missing: run `uv run tools/symbols.py`")
    return json.loads(p.read_text())["functions"]


@pytest.fixture(scope="module")
def index():
    p = ghidra_export.OUT / "index.tsv"
    if not p.exists():
        pytest.skip("build/ghidra/export missing: run `uv run --group ghidra tools/ghidra_export.py`")
    rows = p.read_text().splitlines()[1:]
    return [
        dict(zip(["addr", "size", "category", "file", "symbol", "demangled"], r.split("\t"), strict=True))
        for r in rows
    ]


def test_one_file_per_in_scope_unit(units, index):
    scope = {int(u["addr"], 16) for u in units if ghidra_export.in_scope(u)}
    assert {int(r["addr"], 16) for r in index} == scope
    files = {p.relative_to(ghidra_export.OUT).as_posix() for p in ghidra_export.OUT.rglob("*.c")}
    assert files == {r["file"] for r in index}
    assert len(files) == len(scope)


def test_no_fun_names_for_dynsym_addresses(units, index):
    named = {int(u["addr"], 16) for u in units if u["symbol"]}
    bad = set()
    for r in index:
        text = (ghidra_export.OUT / r["file"]).read_text()
        bad |= {int(m, 16) for m in FUN_RE.findall(text)} & named
    assert not bad, f"{len(bad)} symbolized functions still FUN_: {sorted(map(hex, bad))[:10]}"


def test_file_names():
    u = {"addr": "0xdeb710", "category": "game", "symbol": "x", "demangled": "rglString::operator<<(int)"}
    assert ghidra_export.file_name(u) == "game/rglString::operator_ltlt_int@00deb710.c"
    u |= {"demangled": "A::operator()(int) const"}
    assert ghidra_export.file_name(u) == "game/A::operator_call_int_const@00deb710.c"
    u |= {"demangled": "", "symbol": "", "category": "static_init"}
    assert ghidra_export.file_name(u) == "static_init/static_init@00deb710.c"

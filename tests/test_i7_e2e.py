"""I7 acceptance on the real game (slow: ~26 s per boot). Opt in with WBRE_E2E=1.

Needs the pinned binary, gamescope, the toolchain image and a module named
Native. Runs sequentially (one GPU, little free VRAM).
"""

import os
from pathlib import Path

import pytest

import build_wbre
import e2e
import wbre_config

ROOT = wbre_config.ROOT
OUT = ROOT / "build" / "tests" / "i7e2e"
HOOK = "_Z17rgl_get_thread_idv"

pytestmark = pytest.mark.skipif(os.environ.get("WBRE_E2E") != "1", reason="slow game E2E: set WBRE_E2E=1")


def _build(name: str, src: str) -> Path:
    out = OUT / name
    assert build_wbre.main(["--src", src, "--out", str(out)]) == 0
    return out / "libwbre.so"


def test_e1_baseline():
    r = e2e.run_e1(None, name="t-base")
    assert r["ok"], r


def test_e1_empty_table():
    r = e2e.run_e1(_build("empty", "none"), name="t-empty")
    assert r["ok"], r


def test_e1_injected_leaf():
    lib = _build("src", str(ROOT / "src"))
    r = e2e.run_e1(lib, name="t-leaf")
    assert r["ok"], r
    assert r["hits"].get(HOOK, 0) > 0, r["hits"]
    r = e2e.run_e1(lib, {"WBRE_DISABLE": HOOK}, name="t-leaf-off")
    assert r["ok"], r
    assert HOOK not in r["hits"]


def test_e1_broken_replacement_attributed():
    lib = _build("broken", str(ROOT / "tests" / "fixtures" / "i7" / "game_broken"))
    r = e2e.run_e1(lib, timeout=60, name="t-broken")
    assert not r["ok"]
    assert r["crashed"]
    assert "[wbre] attribution: rgl_get_thread_id() @ 0xeb9bc0" in r["crash"]


def test_e3_custom_battle_cycle():
    lib = _build("src", str(ROOT / "src"))
    r = e2e.run_e1(lib, name="t-e3", scenario="E3")
    assert r["ok"], r
    assert r["exit_status"] == 0, r
    assert len(r["cycles"]) == 2, r
    assert r["hits"].get(HOOK, 0) > 0, r["hits"]

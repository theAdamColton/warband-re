"""I4 acceptance: every reconstructed src/ function MATCHes with the configured flags.

Match build: non-PIC, [flags].src + [tu_flags] from config/build.toml. Needs
the toolchain image, the pinned binary and build/units.json.
"""

from pathlib import Path

import pytest

import build_wbre
import compare
import gate
import wbre_config

ROOT = wbre_config.ROOT
SOURCES = sorted((ROOT / "src").rglob("*.cpp"))


def _ready() -> str | None:
    if why := wbre_config.toolchain_missing():
        return why
    if not (ROOT / "build" / "units.json").exists():
        return "run `uv run tools/symbols.py` first"
    try:
        wbre_config.require_target(wbre_config.load())
    except SystemExit:
        return "pinned game binary not available"
    return None


pytestmark = pytest.mark.skipif(_ready() is not None, reason=_ready() or "")


@pytest.fixture(scope="module")
def target() -> compare.Target:
    return compare.Target(wbre_config.require_target(wbre_config.load()), ROOT / "build" / "units.json")


@pytest.mark.parametrize("src", SOURCES, ids=lambda p: str(p.relative_to(ROOT / "src")))
def test_src_matches_with_configured_flags(src: Path, target: compare.Target):
    cfg = build_wbre.load_build_config()
    flags = [*cfg["flags"]["src"], *build_wbre.tu_flags(cfg, src)]
    res = gate.check_file(src, flags, "test_" + src.stem, target)  # same check as the merge gate, uncached
    assert res["ok"], res["error"]


def test_cache_key_follows_includes(tmp_path: Path):
    (tmp_path / "a.h").write_text("int x;\n")
    (tmp_path / "b.h").write_text('#include "a.h"\n')
    src = tmp_path / "f.cpp"
    src.write_text('#include "b.h"\n')
    k1 = gate.cache_key(src, ["-O2"], b"")
    (tmp_path / "a.h").write_text("int y;\n")
    assert gate.cache_key(src, ["-O2"], b"") != k1
    assert gate.cache_key(src, ["-O1"], b"") != gate.cache_key(src, ["-O2"], b"")

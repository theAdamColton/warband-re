"""I4 acceptance: every reconstructed src/ function MATCHes with the configured flags.

Match build: non-PIC, [flags].src + [tu_flags] from config/build.toml. Needs
the toolchain image, the pinned binary and build/units.json.
"""

import subprocess
from pathlib import Path

import pytest

import build_wbre
import compare
import wbre_config

ROOT = wbre_config.ROOT
OUT = ROOT / "build" / "tests" / "i4"  # inside the repo: the toolchain container only mounts the repo
GXX = str(ROOT / "tools" / "bin" / "wbre-g++")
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
    obj = OUT / str(src.relative_to(ROOT).with_suffix(".o")).replace("/", "__")
    obj.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run([GXX, *flags, "-c", str(src), "-o", str(obj)], check=True)

    of = compare.ObjFile(obj)
    funcs = [n for n in build_wbre.defined_functions(obj, weak=False) if target.locate(n)]
    assert funcs, f"{src}: no function maps to the target"
    bad = []
    for n in funcs:
        addr, size = target.locate(n) or (0, 0)
        res = compare.compare(of.func(n), target, addr, size)
        if res.status != "MATCH":
            bad.append(compare.render(res))
    assert not bad, "\n\n".join(bad)

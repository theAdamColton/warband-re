"""I7 hermetic loader checks on a small host exe (tests/fixtures/i7/host.cpp).

The host is non-PIE -rdynamic like the game; libwbre.so is built from a
replacement dir with tools/build_wbre.py and preloaded. Covers patching, hit
counters, enable/disable lists, the empty table, inertness in foreign
processes and crash attribution.
"""

import os
import shutil
import subprocess
from pathlib import Path

import pytest

import build_wbre
import wbre_config

FIX = wbre_config.ROOT / "tests" / "fixtures" / "i7"
GXX = str(wbre_config.ROOT / "tools" / "bin" / "wbre-g++")
BASE = "140"  # host output with the original answer()
REPL = "3009"
OUT = wbre_config.ROOT / "build" / "tests" / "i7"  # with repl/answer.cpp (1000 + x)


def _image_present() -> bool:
    if not shutil.which("docker"):
        return False
    image = os.environ.get("WBRE_TOOLCHAIN_IMAGE", "wbre-gcc54")
    r = subprocess.run(["docker", "image", "inspect", image], check=False, capture_output=True)
    return r.returncode == 0


pytestmark = pytest.mark.skipif(not _image_present(), reason="run `tools/compilers.sh build` first")


@pytest.fixture(scope="module")
def host() -> Path:
    d = OUT
    shutil.rmtree(d, ignore_errors=True)
    d.mkdir(parents=True)
    shutil.copy(FIX / "host.cpp", d)
    subprocess.run([GXX, "-O2", "-rdynamic", "host.cpp", "-o", "host"], cwd=d, check=True)
    return d / "host"


def _lib(host: Path, tmp: Path, src: str) -> Path:
    out = tmp / f"wbre_{src}"
    srcarg = "none" if src == "none" else str(FIX / src)
    rc = build_wbre.main(["--src", srcarg, "--target", str(host), "--units", "none", "--out", str(out)])
    assert rc == 0
    return out / "libwbre.so"


@pytest.fixture(scope="module")
def libs(host) -> dict[str, Path]:
    tmp = host.parent  # inside the repo: the toolchain container only mounts the repo
    return {s: _lib(host, tmp, s) for s in ("repl", "broken", "none")}


def _run(host: Path, lib: Path | None, tmp: Path, **env: str) -> subprocess.CompletedProcess:
    e = {**os.environ, "WBRE_HITS": str(tmp / "hits.txt"), "WBRE_CRASH": str(tmp / "crash.txt"), **env}
    if lib is not None:
        e["LD_PRELOAD"] = str(lib)
    return subprocess.run([str(host)], env=e, capture_output=True, text=True, check=False, timeout=30)


def _hits(tmp: Path) -> dict[str, int]:
    p = tmp / "hits.txt"
    if not p.exists():
        return {}
    return {sym: int(n) for _, n, sym in (ln.split(" ", 2) for ln in p.read_text().splitlines())}


def test_baseline(host, tmp_path):
    assert _run(host, None, tmp_path).stdout.strip() == BASE


def test_patch_and_hits(host, libs, tmp_path):
    r = _run(host, libs["repl"], tmp_path)
    assert r.returncode == 0, r.stderr
    assert r.stdout.strip() == REPL
    assert "patched 1/1" in r.stderr  # tiny() is 3 bytes: skipped at build time
    assert _hits(tmp_path) == {"_Z6answeri": 3}


@pytest.mark.parametrize("spec", ["_Z6answeri", "answer(int)", "0x400850", "0x400000-0x500000"])
def test_disable(host, libs, tmp_path, spec):
    r = _run(host, libs["repl"], tmp_path, WBRE_DISABLE=spec)
    assert r.stdout.strip() == BASE
    assert "patched 0/1" in r.stderr


def test_enable_list(host, libs, tmp_path):
    assert _run(host, libs["repl"], tmp_path, WBRE_ENABLE="answer(int)").stdout.strip() == REPL
    assert _run(host, libs["repl"], tmp_path, WBRE_ENABLE="_Z4tinyi").stdout.strip() == BASE


def test_quiet(host, libs, tmp_path):
    assert "[wbre]" not in _run(host, libs["repl"], tmp_path, WBRE_QUIET="1").stderr


def test_empty_table(host, libs, tmp_path):
    r = _run(host, libs["none"], tmp_path)
    assert r.returncode == 0
    assert r.stdout.strip() == BASE


def test_inert_in_foreign_process(libs):
    """Preloaded into a process whose image lacks the hook addresses: no-op."""
    r = subprocess.run(
        ["sh", "-c", "echo ok"],
        env={**os.environ, "LD_PRELOAD": str(libs["repl"])},
        capture_output=True,
        text=True,
        check=False,
    )
    assert (r.returncode, r.stdout.strip()) == (0, "ok")


def test_crash_attributed(host, libs, tmp_path):
    r = _run(host, libs["broken"], tmp_path)
    assert r.returncode == -6  # SIGABRT chained to the default action
    crash = (tmp_path / "crash.txt").read_text()
    assert "[wbre] attribution: answer(int) @ 0x400850" in crash
    assert "answer(int) replacement" in crash
    assert _hits(tmp_path) == {"_Z6answeri": 1}


def test_crash_without_replacement_not_attributed(host, libs, tmp_path):
    r = _run(host, libs["broken"], tmp_path, WBRE_DISABLE="_Z6answeri")
    assert r.returncode == 0
    assert not (tmp_path / "crash.txt").exists()

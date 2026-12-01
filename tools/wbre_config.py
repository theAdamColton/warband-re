"""Shared config loader and target pinning (unit I1).

Precedence: environment (WBRE_<SECTION>_<KEY>) > config/local.toml > defaults.
Every tool calls `load()` then `require_target()` before touching the binary.
"""

from __future__ import annotations

import hashlib
import os
import shutil
import subprocess
import sys
import tomllib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CONFIG_DIR = ROOT / "config"
# Data generated from the binary on the host (units.json, symbols.db, ghidra/, toolchain/):
# never in git. Sandboxes and the merge queue read the host's copy (WBRE_DATA=/upstream/build).
DATA = Path(os.environ.get("WBRE_DATA") or ROOT / "build")


class TargetMismatch(SystemExit):
    pass


def _read_toml(path: Path) -> dict:
    if not path.exists():
        return {}
    with path.open("rb") as f:
        return tomllib.load(f)


def load(local_path: Path | None = None) -> dict:
    cfg = _read_toml(local_path or CONFIG_DIR / "local.toml")
    for env_key, value in os.environ.items():
        if not env_key.startswith("WBRE_"):
            continue
        parts = env_key[5:].lower().split("_", 1)
        if len(parts) == 2:
            cfg.setdefault(parts[0], {})[parts[1]] = value
    for key, value in cfg.get("paths", {}).items():
        if isinstance(value, str) and value:
            cfg["paths"][key] = str(Path(value).expanduser())
    cfg["target"] = _read_toml(CONFIG_DIR / "target.toml")
    return cfg


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def require_target(cfg: dict, which: str = "client") -> Path:
    """Return the verified binary path, or exit if missing/mismatched."""
    tgt = cfg["target"][which]
    game_dir = cfg.get("paths", {}).get("game_dir")
    if not game_dir:
        raise TargetMismatch(
            "paths.game_dir is not set: copy config/local.toml.example to "
            "config/local.toml or set WBRE_PATHS_GAME_DIR"
        )
    binary = Path(game_dir) / tgt["binary"]
    if not binary.is_file():
        raise TargetMismatch(f"binary not found: {binary}")
    actual = sha256_file(binary)
    if actual != tgt["sha256"]:
        raise TargetMismatch(
            f"hash mismatch for {binary}\n  expected {tgt['sha256']}\n"
            f"  actual   {actual}\nRefusing to run on an unpinned binary."
        )
    return binary


if __name__ == "__main__":
    path = require_target(load())
    print(f"OK {path}")
    sys.exit(0)


def toolchain_missing() -> str | None:
    """Why tools/bin/wbre-gcc can't run here, or None if it can.

    Docker image wbre-gcc54 on the host; the chroot copy in the agent sandbox.
    """
    chroot = os.environ.get("WBRE_TOOLCHAIN_CHROOT")
    if chroot:
        return None if Path(chroot, "usr/bin/g++-5").exists() else f"toolchain chroot {chroot} incomplete"
    if not shutil.which("docker"):
        return "docker missing"
    image = os.environ.get("WBRE_TOOLCHAIN_IMAGE", "wbre-gcc54")
    if subprocess.run(["docker", "image", "inspect", image], check=False, capture_output=True).returncode:
        return "run `tools/compilers.sh build` first"
    return None

"""Machine settings and the pinned target binary.

Precedence: environment (WBRE_<SECTION>_<KEY>) > config/config.yaml > config/template.yaml.
The template is the schema: unknown keys and wrong types are errors. Empty paths are discovered.

  uv run tools/wbre_config.py            # show the resolved settings and what is missing
  uv run tools/wbre_config.py --target   # print the path of the verified game binary
  uv run tools/wbre_config.py --sh       # resolved settings as WBRE_* shell assignments
"""

from __future__ import annotations

import argparse
import hashlib
import os
import re
import shlex
import shutil
import subprocess
import sys
import tomllib
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parent.parent
CONFIG_DIR = ROOT / "config"
TEMPLATE = CONFIG_DIR / "template.yaml"
USER_CONFIG = CONFIG_DIR / "config.yaml"
TOOLCHAIN_IMAGE = "wbre-gcc54"
STEAM_ROOTS = (
    ".local/share/Steam",
    ".steam/steam",
    ".steam/root",
    ".var/app/com.valvesoftware.Steam/.local/share/Steam",
    "snap/steam/common/.local/share/Steam",
)
GAME_FOLDER = "steamapps/common/MountBlade Warband"


class ConfigError(SystemExit):
    pass


class TargetMismatch(SystemExit):
    pass


def _read_yaml(path: Path) -> dict:
    try:
        doc = yaml.safe_load(path.read_text())
    except yaml.YAMLError as e:
        raise ConfigError(f"{path}: {e}") from None
    if doc is not None and not isinstance(doc, dict):
        raise ConfigError(f"{path}: expected `section:` mappings")
    return doc or {}


def _env_name(section: str, key: str) -> str:
    return f"WBRE_{section}_{key}".upper()


def _apply_user(cfg: dict, user: dict, path: Path) -> None:
    for section, values in user.items():
        if section not in cfg:
            raise ConfigError(f"{path}: unknown section '{section}' (see config/template.yaml)")
        if values is not None and not isinstance(values, dict):
            raise ConfigError(f"{path}: '{section}' must be a mapping")
        for key, value in (values or {}).items():
            if key not in cfg[section]:
                raise ConfigError(f"{path}: unknown key '{section}.{key}' (see config/template.yaml)")
            if value is None:  # `key:` with nothing after it: keep the default
                continue
            want = type(cfg[section][key])
            if type(value) is not want:
                raise ConfigError(f"{path}: {section}.{key} must be {want.__name__}, got {value!r}")
            cfg[section][key] = value


def _apply_env(cfg: dict) -> None:
    for section, values in cfg.items():
        for key, default in values.items():
            name = _env_name(section, key)
            raw = os.environ.get(name)
            if not raw:
                continue
            try:
                values[key] = type(default)(raw)
            except ValueError:
                raise ConfigError(f"{name} must be {type(default).__name__}, got {raw!r}") from None


def find_game_dir(binary: str) -> str:
    """The game's folder in any Steam library, or ''."""
    for rel in STEAM_ROOTS:
        root = Path.home() / rel
        index = root / "steamapps" / "libraryfolders.vdf"
        libraries = [root]
        if index.is_file():
            libraries += map(Path, re.findall(r'"path"\s+"([^"]+)"', index.read_text(errors="replace")))
        for lib in libraries:
            if (lib / GAME_FOLDER / binary).is_file():
                return str(lib / GAME_FOLDER)
    return ""


def _find_ghidra() -> str:
    for cand in (os.environ.get("GHIDRA_INSTALL_DIR"), "/opt/ghidra", "/usr/share/ghidra"):
        if cand and Path(cand, "support", "analyzeHeadless").is_file():
            return cand
    return ""


def _find_reference() -> str:
    sibling = ROOT.parent / "mountandblade-decomp"
    return str(sibling) if (sibling / "src").is_dir() else ""


def load(path: Path = USER_CONFIG) -> dict:
    """Resolved settings, plus the pinned target under "target"."""
    cfg = _read_yaml(TEMPLATE)
    if path.exists():
        _apply_user(cfg, _read_yaml(path), path)
    _apply_env(cfg)
    with (CONFIG_DIR / "target.toml").open("rb") as f:
        target = tomllib.load(f)
    paths = cfg["paths"]
    for section, key in [("paths", k) for k in paths] + [("sandbox", "home")]:
        if value := cfg[section][key]:
            cfg[section][key] = str(ROOT / Path(value).expanduser())
    paths["game_dir"] = paths["game_dir"] or find_game_dir(target["client"]["binary"])
    paths["ghidra_dir"] = paths["ghidra_dir"] or _find_ghidra()
    paths["data_dir"] = paths["data_dir"] or str(ROOT / "build")
    paths["reference_dir"] = paths["reference_dir"] or _find_reference()
    return {**cfg, "target": target}


def as_env(cfg: dict) -> dict[str, str]:
    """Settings as the environment variables that reproduce them (other checkouts, containers)."""
    return {
        _env_name(section, key): str(value)
        for section, values in cfg.items()
        if section != "target"
        for key, value in values.items()
    }


def sha256_file(path: Path) -> str:
    with path.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def require_target(cfg: dict, which: str = "client") -> Path:
    """Return the verified binary path, or exit if missing/mismatched."""
    tgt = cfg["target"][which]
    game_dir = cfg["paths"].get("game_dir")
    if not game_dir:
        raise TargetMismatch(
            f"{tgt['binary']} not found in any Steam library: "
            "set paths.game_dir in config/config.yaml (see config/template.yaml)"
        )
    binary = Path(game_dir) / tgt["binary"]
    if not binary.is_file():
        raise TargetMismatch(f"binary not found: {binary} (paths.game_dir)")
    actual = sha256_file(binary)
    if actual != tgt["sha256"]:
        raise TargetMismatch(
            f"hash mismatch for {binary}\n  expected {tgt['sha256']} (version {tgt['version']})\n"
            f"  actual   {actual}\nRefusing to run on an unpinned binary."
        )
    return binary


def toolchain_missing() -> str | None:
    """Why tools/bin/wbre-gcc can't run here, or None if it can.

    Docker image on the host; the chroot copy of it in an agent sandbox.
    """
    chroot = os.environ.get("WBRE_TOOLCHAIN_CHROOT")
    if chroot:
        return None if Path(chroot, "usr/bin/g++-5").exists() else f"toolchain chroot {chroot} incomplete"
    if not shutil.which("docker"):
        return "docker missing"
    if subprocess.run(
        ["docker", "image", "inspect", TOOLCHAIN_IMAGE], check=False, capture_output=True
    ).returncode:
        return "run `tools/compilers.sh build` first"
    return None


_CFG = load()
DATA = Path(_CFG["paths"]["data_dir"])
SANDBOX_HOME = Path(_CFG["sandbox"]["home"])
REFERENCE = Path(_CFG["paths"]["reference_dir"]) if _CFG["paths"]["reference_dir"] else None
# tools/bin/wbre-gcc is a shell script that can't read the YAML; child processes inherit this.
os.environ["WBRE_PATHS_DATA_DIR"] = str(DATA)


def _report(cfg: dict) -> int:
    print("settings (environment > config/config.yaml > config/template.yaml)")
    for section, values in cfg.items():
        if section != "target":
            for key, value in values.items():
                print(f"  {section + '.' + key:<24} {value if value != '' else '-'}")
    try:
        require_target(cfg)
        target_error = None
    except TargetMismatch as e:
        target_error = str(e)
    data = Path(cfg["paths"]["data_dir"])
    no_ghidra = None if cfg["paths"]["ghidra_dir"] else "not found (optional; only for ghidra_export.py)"
    checks = [
        ("game binary", target_error),
        ("toolchain", toolchain_missing()),
        ("symbol data", None if (data / "units.json").exists() else "run `uv run tools/symbols.py`"),
        ("ghidra", no_ghidra),
    ]
    print("status")
    for name, problem in checks:
        print(f"  {name:<24} {problem or 'ok'}")
    return 1 if target_error else 0


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    mode = ap.add_mutually_exclusive_group()
    mode.add_argument("--target", action="store_true", help="print the verified game binary's path")
    mode.add_argument("--sh", action="store_true", help="print the settings as shell assignments")
    a = ap.parse_args(argv)
    if a.target:
        print(require_target(_CFG))
    elif a.sh:
        for name, value in as_env(_CFG).items():
            print(f"{name}={shlex.quote(value)}")
    else:
        return _report(_CFG)
    return 0


if __name__ == "__main__":
    sys.exit(main())

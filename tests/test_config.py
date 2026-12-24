"""Settings precedence and validation, Steam discovery, and the target pin. Needs no game install."""

import hashlib
import subprocess
from pathlib import Path

import pytest

import wbre_config


@pytest.fixture(autouse=True)
def clean_env(monkeypatch, tmp_path):
    for name in wbre_config.as_env(wbre_config.load()):
        monkeypatch.delenv(name, raising=False)
    monkeypatch.delenv("GHIDRA_INSTALL_DIR", raising=False)
    monkeypatch.setenv("HOME", str(tmp_path / "home"))


def _config(tmp_path: Path, text: str) -> Path:
    p = tmp_path / "config.yaml"
    p.write_text(text)
    return p


def test_defaults_without_user_config(tmp_path):
    cfg = wbre_config.load(tmp_path / "missing.yaml")
    assert cfg["paths"]["game_dir"] == ""
    assert cfg["paths"]["data_dir"] == str(wbre_config.ROOT / "build")
    assert cfg["sandbox"]["home"] == str(tmp_path / "home/.local/share/wbre-sandbox")


def test_env_beats_user_config_beats_template(tmp_path, monkeypatch):
    p = _config(tmp_path, "paths:\n  game_dir: ~/game\n  data_dir: other/build\nbuild:\n  jobs: 3\n")
    cfg = wbre_config.load(p)
    assert cfg["paths"]["game_dir"] == str(tmp_path / "home/game")
    assert cfg["paths"]["data_dir"] == str(wbre_config.ROOT / "other/build")
    assert (cfg["build"]["jobs"], cfg["sandbox"]["jobs"]) == (3, 2)
    monkeypatch.setenv("WBRE_BUILD_JOBS", "7")
    assert wbre_config.load(p)["build"]["jobs"] == 7


def test_blank_keys_and_sections_keep_defaults(tmp_path):
    cfg = wbre_config.load(_config(tmp_path, "paths:\nsandbox:\n  cpus:\n"))
    assert cfg["sandbox"]["cpus"] == 3


@pytest.mark.parametrize(
    ("text", "message"),
    [
        ("path:\n  game_dir: x\n", "unknown section 'path'"),
        ("paths:\n  gamedir: x\n", "unknown key 'paths.gamedir'"),
        ("build:\n  jobs: many\n", "build.jobs must be int"),
        ("- paths\n", "expected `section:` mappings"),
        ("paths: [\n", "config.yaml"),
    ],
)
def test_bad_user_config_is_rejected(tmp_path, text, message):
    with pytest.raises(wbre_config.ConfigError, match=message):
        wbre_config.load(_config(tmp_path, text))


def test_bad_env_value_is_rejected(tmp_path, monkeypatch):
    monkeypatch.setenv("WBRE_BUILD_JOBS", "many")
    with pytest.raises(wbre_config.ConfigError, match="WBRE_BUILD_JOBS must be int"):
        wbre_config.load(tmp_path / "missing.yaml")


@pytest.mark.parametrize("root", wbre_config.STEAM_ROOTS)
def test_game_found_in_secondary_steam_library(tmp_path, root):
    index = tmp_path / "home" / root / "steamapps/libraryfolders.vdf"
    index.parent.mkdir(parents=True)
    library = tmp_path / "big disk"
    index.write_text(f'"libraryfolders"\n{{\n\t"1"\n\t{{\n\t\t"path"\t\t"{library}"\n\t}}\n}}\n')
    game = library / wbre_config.GAME_FOLDER
    game.mkdir(parents=True)
    (game / "mb_warband_linux").touch()
    assert wbre_config.load(tmp_path / "missing.yaml")["paths"]["game_dir"] == str(game)


def test_shell_output_round_trips(tmp_path, monkeypatch, capsys):
    monkeypatch.setenv("WBRE_PATHS_GAME_DIR", "/games/it's $HOME")
    monkeypatch.setattr(wbre_config, "_CFG", wbre_config.load(tmp_path / "missing.yaml"))
    assert wbre_config.main(["--sh"]) == 0
    script = capsys.readouterr().out + 'printf %s "$WBRE_PATHS_GAME_DIR"'
    out = subprocess.run(["bash", "-euc", script], check=True, capture_output=True, text=True).stdout
    assert out == "/games/it's $HOME"


def _target(game_dir: str, content: bytes) -> dict:
    pin = {"binary": "game", "version": "1", "sha256": hashlib.sha256(content).hexdigest()}
    return {"paths": {"game_dir": game_dir}, "target": {"client": pin}}


def test_target_pin(tmp_path):
    (tmp_path / "game").write_bytes(b"original")
    assert wbre_config.require_target(_target(str(tmp_path), b"original")) == tmp_path / "game"
    with pytest.raises(wbre_config.TargetMismatch, match="hash mismatch"):
        wbre_config.require_target(_target(str(tmp_path), b"patched"))
    with pytest.raises(wbre_config.TargetMismatch, match="binary not found"):
        wbre_config.require_target(_target(str(tmp_path / "nowhere"), b"original"))
    with pytest.raises(wbre_config.TargetMismatch, match=r"config/config\.yaml"):
        wbre_config.require_target(_target("", b"original"))

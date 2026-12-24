from pathlib import Path

import pytest

import wbre_config


@pytest.fixture(scope="session")
def game_binary() -> Path:
    """The verified game binary; skips where the game isn't installed."""
    try:
        return wbre_config.require_target(wbre_config.load())
    except wbre_config.TargetMismatch as e:
        pytest.skip(str(e))

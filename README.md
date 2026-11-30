# warband-re

Tooling and reconstructed source for the Warband Linux engine. See `docs/PLAN.md`.

## Setup

```
cp config/local.toml.example config/local.toml   # set paths.game_dir etc.
uv sync                                          # creates .venv from uv.lock
```

All Python runs through uv.

```
uv run tools/wbre_config.py     # verify the pinned binary
uv run pytest                   # all unit checks
uv add <pkg>                    # add a dependency (updates pyproject.toml + uv.lock)
```

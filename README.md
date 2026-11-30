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
uv run tools/symbols.py         # I3: build/symbols.db + build/units.json (~4 s; rerun when binary/script changes)
uv run pytest                   # all unit checks
uv run ruff check . && uv run ruff format --check .   # lint (incl. PLC0415: imports at top level only) + format
uv run ty check                 # type check
uv add <pkg>                    # add a dependency (updates pyproject.toml + uv.lock)
```

## Toolchain (I2)

Needs docker. Builds GCC 5.4.0 exactly as it built the game (`~16.04.10`):

```
tools/compilers.sh build        # fetch hash-pinned debs, build image wbre-gcc54
tools/compilers.sh check        # compiler .comment must equal the binary's
tools/bin/wbre-g++ -O2 -c foo.cpp -o foo.o
```

GCC 5 defaults to C++98 (`-std=gnu++98`).

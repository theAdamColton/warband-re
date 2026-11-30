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

## Comparator (I5)

```
tools/bin/wbre-g++ <flags> -c foo.cpp -o build/foo.o
uv run tools/compare.py build/foo.o _Z3foov      # MATCH / MISMATCH + diff, exit 0 / 1
```

The right flags differ per source file in the original and are settled by
unit I4. `-O2 -fstack-protector-strong -D_FORTIFY_SOURCE=2` is only the
fixture baseline; e.g. the rgl/mbnet code also needs `-fno-optimize-sibling-calls`.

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
uv run tools/check.py           # everything: ruff, ruff format, ty, clang-format, lint_src, pytest
uv run tools/check.py --fix     # apply ruff/clang-format fixes first (--fast skips pytest)
uv run pytest                   # unit checks only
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

`assert()` tolerance: at `__assert_fail` calls the line number and `__FILE__`
path may differ from the original (result `MATCH [ASSERT_LINE ASSERT_FILE]`);
the expression and function strings must match. `--strict` disables this.
Compiler-split pieces of a function (`.part.N`, `.isra.N`, `.constprop.N`,
`.cold`, e.g. the assert path in `.text.unlikely`) are compared recursively.

## C++ lint

- `clang-format` (pinned in uv): light C++03 style in `.clang-format`; whitespace/braces only.
- `tools/lint_src.py`: bans inline asm, `#pragma GCC optimize/push_options/target`
  and `__attribute__((optimize/target))` in reconstructed code (no per-function cheating).
- GCC warning flags in `config/build.toml` (hook code `-Werror`, game code warnings only).
- clang-tidy arrives with I7.

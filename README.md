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
uv run tools/check.py           # everything: ruff, ruff format, ty, clang-format, lint_src, clang-tidy, pytest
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
- `tools/tidy.py`: clang-tidy (pinned in uv, checks in `.clang-tidy`: curated
  `bugprone-*`, `performance-*`, a few `cert-*`/analyzer; no `modernize-*`)
  over `build/wbre/compile_commands.json`, parsed against GCC 5.4's own headers
  (copied once from the image into `build/toolchain/sysroot`). Findings in
  `hook/` fail; findings in `src/` are only reported. `check.py` runs it once
  the compile db exists.

## Hook loader (I7)

```
uv run tools/build_wbre.py                 # src/ -> build/wbre/libwbre.so (+ compile_commands.json)
uv run tools/build_wbre.py --src none --out build/wbre_empty    # empty table
```

Each function defined in `src/` replaces the original at the same symbol:
the entry gets a jump to a trampoline that counts hits and jumps to the
replacement. Original bytes are checked before patching. Runtime env:

| Variable | Effect |
|---|---|
| `WBRE_ENABLE` / `WBRE_DISABLE` | comma lists: hex address, `lo-hi` range, mangled or demangled name |
| `WBRE_HITS` | file for `addr hits symbol` lines (written at exit and on SIGTERM) |
| `WBRE_CRASH` | crash report file (backtrace + `[wbre] attribution: <fn>`) |
| `WBRE_QUIET` | no banner |

The loader does nothing in processes that aren't the game.

## E2E (I7 minimal, grows in I8a)

Needs `gamescope`, `libcurl-gnutls` (Arch: `pacman -S libcurl-gnutls`) and a
`Modules/Native`. Steam is not needed: a test-only shim stands in (see PLAN).

```
uv run tools/e2e.py e1 --wbre none          # original game -> main menu (~26 s)
uv run tools/e2e.py e1                      # with build/wbre/libwbre.so; prints hits
uv run tools/e2e.py e1 --env WBRE_DISABLE=_Z17rgl_get_thread_idv
WBRE_E2E=1 uv run pytest tests/test_i7_e2e.py   # I7 acceptance on the game (~2 min)
```

Output goes to `build/e2e/runs/<id>/` (`result.json`, `stdout.txt`, the
game's `rgl_log.txt`, hits, crash report).

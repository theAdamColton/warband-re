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

GCC 5 defaults to C++98; the game was built as C++11, so match builds pass `-std=gnu++11` (`config/build.toml`).

## Comparator (I5)

```
tools/bin/wbre-g++ <flags> -c foo.cpp -o build/foo.o
uv run tools/compare.py build/foo.o _Z3foov      # MATCH / MISMATCH + diff, exit 0 / 1
```

Match-build flags come from `config/build.toml` (`[flags].src` plus any
`[tu_flags]`), settled by unit I4: `-O2 -fstack-protector-strong -D_FORTIFY_SOURCE=2`.

## Flag discovery (I4)

```
uv run tools/flags.py                       # every src/ file under a 96-set flag matrix (~15 s)
uv run tools/flags.py src/rgl/rgl_io.cpp --show   # one file, diffs for the first set
uv run pytest tests/test_i4_flags.py        # every src/ function MATCHes with the configured flags
```

Per file it prints the flag values that all matching sets allow (`@O2:` marks
dimensions read among the -O2 sets only). When a new function only matches
with something else, first look for a source-level cause (e.g. a narrower
return type blocks a tail call) before adding a `[tu_flags]` entry.

`assert()` tolerance: at `__assert_fail` calls the line number and `__FILE__`
path may differ from the original (result `MATCH [ASSERT_LINE ASSERT_FILE]`);
the expression and function strings must match. `--strict` disables this.
Compiler-split pieces of a function (`.part.N`, `.isra.N`, `.constprop.N`,
`.cold`, e.g. the assert path in `.text.unlikely`) are compared recursively.
A direct call or jump to another function in the same section (a same-file
`static`, a `.part` clone) has no relocation; the comparator decodes it and
resolves it the same way.

## C++ lint

- `clang-format` (pinned in uv): light C++03 style in `.clang-format`; whitespace/braces only.
- `tools/lint_src.py`: bans inline asm, `#pragma GCC optimize/push_options/target`
  and `optimize`/`target` attributes in reconstructed code (inlining attributes are fine).
- GCC warning flags in `config/build.toml` (hook code `-Werror`, game code warnings only).
- `tools/tidy.py`: clang-tidy (pinned in uv, checks in `.clang-tidy`: curated
  `bugprone-*`, `performance-*`, a few `cert-*`/analyzer; no `modernize-*`)
  over `build/wbre/compile_commands.json`, parsed against GCC 5.4's own headers
  (copied once from the image into `build/toolchain/sysroot`). Findings in
  `hook/` fail; findings in `src/` are only reported. `check.py` runs it once
  the compile db exists.

## Ghidra pseudo-C (I6)

Needs Ghidra 12 (`GHIDRA_INSTALL_DIR`, default `/opt/ghidra`) and a JDK.

```
uv run --group ghidra tools/ghidra_export.py           # build/ghidra/export/<category>/<name>@<addr>.c + index.tsv
uv run --group ghidra tools/ghidra_export.py --only 0xdeb710,0x5a1230   # re-export a few
uv run pytest tests/test_i6_ghidra.py
```

Auto-analysis runs once (~7 min) and is cached in `build/ghidra/`; types take ~7 s and the export ~4.5 min (8 decompilers). The
types stage reruns only when its version in `STAGES` changes.
Generated data (`units.json`, `symbols.db`, `ghidra/`) lives in `build/`, or `$WBRE_DATA` if
set: sandboxes and the merge queue read the host's copy (`/upstream/build` in a sandbox), never a copy.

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

## Agent sandboxes and the merge queue

```
tools/sandbox.sh NAME [claude|omp|pi|shell]   # container + new tmux window (inner prefix C-a)
tools/sandbox.sh send NAME "do X"             # type into the agent's pane
tools/sandbox.sh peek NAME 60                 # read it
tools/sandbox.sh sh NAME                      # shell inside; also: attach, ls, stop, rm, build
uv run tools/mergeq.py                        # the gate (sandbox.sh starts it in tmux window "mergeq")
```

Image `wbre-sandbox` (`sandbox/Dockerfile`, built on first use, ~15 s) starts in
under a second. omp, pi and claude are your host installs mounted read-only;
`~/.omp`, `~/.pi`, `~/.claude` are copied in (rsync on every start, without
sessions/caches/history; the sandbox's own sessions stay in
`~/.local/share/wbre-sandbox/NAME/home`); host
networking, so local model endpoints work. GCC 5.4 is the `wbre-gcc54` rootfs
run by chroot (`WBRE_TOOLCHAIN_CHROOT`), so there is no docker socket inside.
Each sandbox gets its own clone (`~/.local/share/wbre-sandbox/NAME`), with
this repo read-only as `origin` (mounted at `/upstream`; `wbre-pr` and the
container's init scripts run live from `/upstream/sandbox`). No E2E inside (no GPU or gamescope).

Agents follow `AGENTS.md` and submit with `wbre-pr`, which pushes to a local
forge. `tools/mergeq.py` fetches each PR. It rejects changes outside
`src/`/`include/`, rebases, runs `tools/gate.py` and checks that no matched
function was lost.

`tools/gate.py` checks:

- clang-format and strict `lint_src`;
- every `src/` function MATCHes with the original's binding: weak = inline in
  a header, global = out of line in a `.cpp`;
- headers (`.h`/`.hpp`; `.inl` fragments only through an includer) are
  compiled alone with `-fkeep-inline-functions`, as for `libwbre.so`;
- a function marked `// WBRE_WIP <symbol>: <why>` (in its file or an
  included header) is compiled but neither counted nor hooked, and must not
  match yet;
- results are cached per file by content, including local includes found
  via `-iquote`/`-I`, so a one-file PR takes about a second.

`uv run tools/gate.py [--fix] FILE...` checks only those files, uncached,
listing each function with its diff.

After the gate, the merge queue fast-forwards `master`. If `master` is checked out, it uses
`merge --ff-only`, so overlapping uncommitted edits make it wait. PR code is
only compiled and parsed on the host, never run. Results go to
`build/mergeq/status/` (`wbre-pr status` inside).

## Attribution & References

- **[mountandblade-decomp](https://github.com/NoahBPeterson/mountandblade-decomp)** by Noah B. Peterson and contributors (GPL-2.0): decompilation of Mount & Blade 1.011 (Windows). Because Warband shares much of the underlying `rgl` engine, DirectX sample framework, TinyXML, and core game subsystems, a sibling checkout at `../mountandblade-decomp` (or `$WBRE_MB_DECOMP`) is optionally mounted read-only inside sandboxes at `/ref/mountandblade-decomp` as a reference for original logic, field names, and idioms (with Warband 1.174 x86_64 disassembly remaining ground truth).

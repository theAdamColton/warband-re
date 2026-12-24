# Tools

Everything Python runs through uv: `uv run tools/<name>.py --help`. Paths come from
`config/template.yaml` and your `config/config.yaml` ([README](../README.md#configuration)).

| Tool | Purpose |
|---|---|
| `wbre_config.py` | show resolved settings, verify the game binary |
| `symbols.py` | build `symbols.db` and `units.json` from the binary (~4 s) |
| `inspect_fn.py` | annotated disassembly of a function; list unmatched functions |
| `op_slice.py` | the same for one opcode of `Operation::run`, the script interpreter |
| `struct_layout.py` | which field of a class is at a given offset |
| `gate.py` | check `src/` and `include/`; the pass/fail for every source change |
| `diff_fn.py` | aligned assembly diff of one function |
| `compare.py` | compare one function in an object file with the original |
| `equiv.py` | behavioural comparison by emulation (`WBRE_EQUIV`) |
| `flags.py` | find which compiler flags make a file match |
| `ghidra_export.py` | pseudo-C for every in-scope function |
| `build_wbre.py`, `e2e.py`, `bisect_e2e.py` | run the game with our code ([RUNTIME.md](RUNTIME.md)) |
| `progress.py` | redraw the README's progress charts from a fresh gate run |
| `check.py` | all linters and tests |

## Toolchain

`tools/compilers.sh build` creates the Docker image `wbre-gcc54`: Ubuntu 16.04 with every gcc-5
package downgraded to `5.4.0-6ubuntu1~16.04.10`, the exact build that compiled the game, from
hash-pinned Launchpad packages. Rootless Docker works too.

`tools/bin/wbre-gcc` and `tools/bin/wbre-g++` behave like `gcc` and `g++` on your files. GCC 5
defaults to C++98; the game was built as C++11, so pass `-std=gnu++11`. The flags for `src/` are
in `config/build.toml`, with the evidence for each.

## Gate

```sh
uv run tools/gate.py                    # everything, cached per file
uv run tools/gate.py --fix FILE...      # these files, uncached, with full diffs
```

It checks that:

- the code passes clang-format and `lint_src.py`, which bans ways to fake a match (inline
  assembly, optimisation pragmas and attributes, lint suppressions);
- every function matches the original, with the original's binding: weak is inline in a header,
  global is out of line in a `.cpp`;
- headers compile on their own (`.inl` files are checked through the header that includes them);
- `WBRE_WIP` functions compile, and don't match yet;
- every `.cpp` has at least one counted function.

## Comparator

```sh
uv run tools/compare.py build/foo.o _Z3foov     # exit 0 = MATCH, 1 = MISMATCH + diff
```

Bytes must be identical except for operands that carry a relocation. Those are resolved on both
sides and must name the same thing, so a call to the wrong function fails. Constants, strings and
jump tables are compared by content. Pieces that GCC splits off (`.part.N`, `.isra.N`,
`.constprop.N`, `.cold`) are compared recursively.

At `assert()` the line number and file path may differ (`MATCH [ASSERT_LINE ASSERT_FILE]`); the
expression and function name must not. `--strict` turns this tolerance off.

## Equivalence checker

`tools/equiv.py` runs our function and the original side by side in an emulator (Unicorn) on
constants harvested from the code, boundary values and random states, and compares results,
memory writes and calls. It samples inputs, so passing is evidence and not proof. Seeds that once
exposed a bug are kept in `config/equiv_seeds.json` and replayed first.

New `WBRE_EQUIV` markers are not accepted; the checker is there for the existing ones.

## Flag discovery

```sh
uv run tools/flags.py                              # every file under a flag matrix
uv run tools/flags.py src/tinyxml/tinystr.cpp --show    # one file, with diffs
```

If a function matches only with other flags, look for a cause in the source first (a narrower
return type blocks a tail call, for example) before adding a `[tu_flags]` entry.

## Ghidra pseudo-C

Optional. Needs Ghidra 12 and a JDK; set `paths.ghidra_dir` if it isn't found.

```sh
uv run --group ghidra tools/ghidra_export.py                    # everything
uv run --group ghidra tools/ghidra_export.py --only 0xdeb710    # re-export some
```

Output: `build/ghidra/export/<category>/<name>@<addr>.c` and `index.tsv`. The analysis takes
several minutes once and is cached. The pseudo-C is a reading aid; the disassembly is the truth.

## Checks

```sh
uv run tools/check.py           # ruff, ty, clang-format, lint_src, clang-tidy, pytest
uv run tools/check.py --fix     # format first
uv run tools/check.py --fast    # without pytest
```

clang-tidy parses the code against GCC 5.4's own headers. It runs once `build/wbre` exists
(`tools/build_wbre.py`); findings in `hook/` fail, findings in `src/` are only reported.

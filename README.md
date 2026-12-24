# warband-re

A matching decompilation of the *Mount & Blade: Warband* 1.174 Linux engine (`mb_warband_linux`,
x86-64): C++ that GCC 5.4.0 compiles to the same machine code as the original.

The reconstructed functions can also be injected into the real game as a preloaded library, so
the full game stays playable while the source is incomplete. The aim is source good enough to
diagnose and fix engine bugs and performance problems on Linux.

**Status (December 2026):** 2,095 functions match, 765 more are behaviourally equivalent under
fuzzing, 61 are in progress. `uv run tools/gate.py` prints the current numbers. Known gameplay
bugs with the injected library are in [docs/ISSUES.md](docs/ISSUES.md).

![Progress by functions and by code bytes: matching, equivalent, remaining](docs/progress.svg)

The charts count the game's own named functions. They leave out Havok, the C++ standard library
and C runtime code, so their totals are lower than the counts above. In-progress functions count
as remaining. `uv run tools/progress.py` redraws them.

> **You need your own copy of the game.** This repository contains no game binaries, assets or
> bytes extracted from them. The tools read your installed copy and refuse any binary whose
> SHA-256 differs from the one pinned in `config/target.toml`. This project is not affiliated
> with TaleWorlds Entertainment.

## Quick start

Requirements:

- x86-64 Linux
- Mount & Blade: Warband 1.174 for Linux, e.g. from Steam
- [uv](https://docs.astral.sh/uv/) (installs Python and all Python packages)
- Docker, for the GCC 5.4.0 toolchain
- `readelf` (binutils) and `curl`
- Optional: Ghidra 12 and a JDK, to [generate pseudo-C](docs/TOOLS.md#ghidra-pseudo-c) as a reading
  aid. It is derived from the game binary, so it isn't included here.

```sh
uv sync
uv run tools/wbre_config.py    # settings, and whether the game was found
tools/compilers.sh build       # GCC 5.4.0 image from hash-pinned packages
tools/compilers.sh check       # compiler version string equals the binary's
uv run tools/symbols.py        # symbol database from your binary
uv run tools/gate.py           # compile everything and compare it with the original
```

The first gate run compiles every file; later runs are cached and take seconds.

## Configuration

Steam installs are found automatically, so most machines need no configuration. To change a
setting, copy the template and keep the keys you need:

```sh
cp config/template.yaml config/config.yaml
```

| File | Committed | Contents |
|---|---|---|
| `config/template.yaml` | yes | every machine setting, documented, with its default |
| `config/config.yaml` | no | your overrides |
| `config/target.toml` | yes | the pinned binary: name, version, SHA-256 |
| `config/build.toml` | yes | compiler flags that reproduce the original |

An environment variable `WBRE_<SECTION>_<KEY>` overrides any setting, e.g.
`WBRE_PATHS_GAME_DIR=/games/warband`. Unknown keys and wrong types are errors.

## Layout

| Path | Contents |
|---|---|
| `src/`, `include/` | reconstructed source |
| `hook/` | the loader that patches reconstructed functions into the running game |
| `tools/` | symbol extraction, comparison, gate, Ghidra export, end-to-end runner |
| `tests/` | tests for the tools; those that need the game or Docker skip without them |
| `config/` | settings, compiler flags, fuzzing seeds |
| `e2e/` | test-only Steam stand-in for automated runs |
| `sandbox/` | containers for running coding agents (optional) |
| `build/` | everything generated from your binary; never committed |

## Documentation

- [CONTRIBUTING.md](CONTRIBUTING.md): how to match a function and submit it
- [docs/TOOLS.md](docs/TOOLS.md): the matching tools
- [docs/RUNTIME.md](docs/RUNTIME.md): run the game with the reconstructed code
- [docs/DESIGN.md](docs/DESIGN.md): scope, facts about the binary, how matching and injection work
- [docs/ISSUES.md](docs/ISSUES.md): known runtime bugs
- [docs/SANDBOX.md](docs/SANDBOX.md): agent sandboxes and the local merge queue
- [AGENTS.md](AGENTS.md): instructions for coding agents

## Third-party code and references

- `src/tinyxml/`: TinyXML 2.6.2 by Lee Thomason, altered to match the binary (zlib license, in
  the file headers).
- `src/nv_dds/`: NVIDIA's `nv_dds` DDS loader from the NVIDIA OpenGL SDK, altered to match the
  binary. This software contains source code provided by NVIDIA Corporation
  ([license](http://developer.download.nvidia.com/licenses/general_license.txt)).
- [mountandblade-decomp](https://github.com/NoahBPeterson/mountandblade-decomp) by Noah B.
  Peterson and contributors (GPL-2.0): decompilation of Mount & Blade 1.011 for Windows, used as
  a reference for logic and names that the two engines share.

Havok is not decompiled; it is only called through the symbols the game exports.

## License

[GPL-2.0](LICENSE) (version 2 only), except the third-party code above, which keeps its own
license. The license covers this repository's source and tools, not the game.

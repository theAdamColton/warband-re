# Running the game with reconstructed code

```sh
uv run tools/build_wbre.py      # src/ -> build/wbre/libwbre.so
```

Preload the library into your own game. Your install is not modified:

```sh
LD_PRELOAD=/path/to/warband-re/build/wbre/libwbre.so ./mb_warband.sh            # terminal
LD_PRELOAD="/path/to/warband-re/build/wbre/libwbre.so:$LD_PRELOAD" %command%    # Steam launch options
```

Every reconstructed function replaces the original; the rest of the game runs as shipped.
`WBRE_WIP` functions are left out. See [ISSUES.md](ISSUES.md) for known bugs and
[DESIGN.md](DESIGN.md#runtime-injection) for how the loader works.

## Loader settings

Environment variables, read once at startup:

| Variable | Effect |
|---|---|
| `WBRE_ENABLE` | replace only these functions |
| `WBRE_DISABLE` | never replace these (applied after `WBRE_ENABLE`) |
| `WBRE_HITS` | write `addr hits symbol` per replaced function to this file, at exit or SIGTERM |
| `WBRE_CRASH` | also write the crash report to this file |
| `WBRE_QUIET` | no startup summary |
| `WBRE_NOFORWARD` | debugging: let our code call our own copies of functions that aren't replaced |

The lists are comma-separated: a hex address, a `lo-hi` range, or a mangled or demangled name.
After a crash, the report's `[wbre] attribution: <function>` line names the replaced function
responsible.

## Automated runs

`tools/e2e.py` boots the real game without a window and drives it with scripted input. It needs:

- `gamescope` on `PATH`, and a GPU
- `libcurl-gnutls.so.4`, which the game links but doesn't ship (`libcurl-gnutls` on Arch,
  `libcurl3-gnutls` on Debian and Ubuntu; newer Ubuntu releases add a `t64` suffix)
- an unmodified `Modules/Native`

Steam is not needed: a test-only shim (`e2e/nosteam_shim.c`) stands in for it.

| Scenario | What it does |
|---|---|
| `e1` | launch to the main menu |
| `e2` | start a custom battle |
| `e3` | play and leave two custom battles in a row |
| `e4` | custom battle; check that friendly troops charge forward |

```sh
uv run tools/e2e.py e1 --wbre none                              # original game, as a baseline
uv run tools/e2e.py e1                                          # with build/wbre/libwbre.so
uv run tools/e2e.py e1 --env WBRE_DISABLE=_Z17rgl_get_thread_idv
WBRE_E2E=1 uv run pytest tests/test_e2e.py                      # loader tests on the real game
```

Each run gets its own `build/e2e/runs/<id>/` with `result.json`, the game's log, screenshots, hit
counts and any crash report. Its `HOME` is private, so your saves and settings are untouched.

## Finding the function behind a bug

```sh
uv run tools/bisect_e2e.py e4 --wbre build/wbre/libwbre.so
```

This halves the set of replaced functions until a failing scenario passes. For bugs without a
scenario, do the same by hand with `WBRE_DISABLE`.

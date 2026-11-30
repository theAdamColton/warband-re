# Working on warband-re as an agent

Goal: C++ that GCC 5.4.0 compiles to the **same bytes** as `mb_warband_linux`
1.174. Read `docs/PLAN.md` and `README.md` first.

## Rules

- Change only `src/` and `include/`. Flags (`config/`), lint rules, tools,
  tests and docs are fixed by the maintainer; the merge queue rejects any PR
  that touches them.
- The compiler flags describe how the game was actually built. If a function
  only matches with other flags, the **source** is wrong: look for a type,
  signature, field layout or statement order that explains it. Example:
  `rgl_get_thread_id` returns `unsigned int`, and that narrowing (not a flag)
  is why `pthread_self()` isn't tail-called.
- No escape hatches in `src/`/`include/`: inline asm, `#pragma` (except
  `once`/`pack`), optimisation or inlining attributes, `NOLINT`,
  `clang-format off`. `tools/lint_src.py` enforces this.
- Never add game binaries, assets or bytes extracted from them. Havok (`hk*`)
  is never reconstructed.
- Stuck on a mismatch? Leave the function out and say why in the PR commit
  message. Don't bend the checks.

## Loop

```
uv run tools/compare.py build/x.o _Z...      # one function: MATCH / diff
uv run tools/flags.py src/rgl/foo.cpp        # which flag sets match (diagnosis only)
uv run tools/check.py                        # what the merge gate runs (plus build_wbre)
```

## Submitting (sandbox)

```
git switch -c <topic>      # one topic per branch
git commit ...             # message: what was reconstructed, any open questions
wbre-pr                    # submit; the host gate rebases, checks, fast-forwards master
wbre-pr status             # PASS / FAIL with the log
wbre-pr sync               # after a merge: rebase onto the new master
```

The gate passes when every `src/` function MATCHes, `tools/check.py` is clean,
and no function master already reconstructs is lost.

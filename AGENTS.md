# Working on warband-re as an agent

Goal: C++ that GCC 5.4.0 compiles to the **same bytes** as `mb_warband_linux`
1.174. Read `docs/PLAN.md` and `README.md` first.

## Rules

- Change only `src/` and `include/`. Flags (`config/`), lint rules, tools,
  tests and docs are fixed by the maintainer; the merge queue rejects any PR
  that touches them.
- **The toolchain is not the problem.** `wbre-g++` is the exact compiler that
  built the game (its `.comment` matches the binary byte for byte, unit I2)
  and the flags in `config/build.toml` match every function reconstructed so
  far. Don't conclude that the compiler, its defaults, its inline limits or a
  distro patch differ, and don't measure compiler thresholds. A mismatch means
  the **source** differs: types, signatures, field layout, statement order,
  or which functions share the translation unit. Example: `rgl_get_thread_id`
  returns `unsigned int`, and that narrowing (not a flag) is why
  `pthread_self()` isn't tail-called.
- **Codegen depends on the surrounding code, not only the function body.**
  GCC decides inlining, tail calls, identical-code folding and `.isra`/`.part`
  clones per translation unit. A `static` helper with one call site in your file
  is inlined (`-finline-functions-called-once`); in the original it may have
  had several callers. Before reshaping a function, look at its neighbours:
  the callers of every static it calls (`edges` in `build/symbols.db`, or the
  `callers:` header line in the Ghidra export) and the functions next to it
  in the binary. Reconstruct related functions together, one class or file
  at a time, so every helper has its real call sites.
- Statics are compared through their callers, and they must have the
  original's shape too. Padding a function, adding fake branches or
  recursion, or splitting it into different files to defeat an optimisation
  are escape hatches, just like attributes.
- No escape hatches in `src/`/`include/`: inline asm, `#pragma` (except
  `once`/`pack`), optimisation or inlining attributes, `NOLINT`,
  `clang-format off`. `tools/lint_src.py` enforces the mechanical ones.
- Never add game binaries, assets or bytes extracted from them. Havok (`hk*`)
  is never reconstructed.
- Stuck on a mismatch for more than a few attempts? Leave the function out,
  submit what matches, and say in the commit message what differs and what you
  tried. Don't bend the checks or the compiler.

## Finding context

```
# callers of 0xdeb710 (swap src_func/target_func for callees)
sqlite3 build/symbols.db "select distinct printf('%x',src_func), demangled from edges
  join functions on addr = src_func where target_func = 0xdeb710"
grep -i rglstring /upstream/build/ghidra/export/index.tsv    # neighbours, files
```

`build/units.json` has every function (address, size, category, symbol,
hookability); `symbols.db` adds the call graph, vtables and PLT names.

## Loop

```
uv run tools/compare.py build/x.o _Z...      # one function: MATCH / diff
uv run tools/flags.py src/rgl/foo.cpp        # which flag sets match (diagnosis only)
uv run tools/gate.py                         # exactly what the merge gate runs (~1 s, cached)
```

## Submitting (sandbox)

```
git switch -c <topic>      # one topic per branch
git commit ...             # message: what was reconstructed, any open questions
wbre-pr                    # submit; the host gate rebases, checks, fast-forwards master
wbre-pr status             # PASS / FAIL with the log
wbre-pr sync               # after a merge: rebase onto the new master
```

The gate passes when every `src/` function MATCHes, clang-format and strict
`lint_src` are clean, and no function master already reconstructs is lost.

## Reference: Ghidra pseudo-C

`build/ghidra/export/` (in a sandbox: `/upstream/build/ghidra/export/`) has
one file per in-scope function, `<category>/<demangled>@<addr>.c`, with
callers/callees and class/vtable types applied; `index.tsv` maps address,
symbol and file. It's a reading aid: the disassembly is the ground truth.

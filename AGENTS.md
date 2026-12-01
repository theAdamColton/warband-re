# Working on warband-re as an agent

Goal: C++ that GCC 5.4.0 compiles to the **same bytes** as `mb_warband_linux` 1.174.

## Loop

```
wbre-pr start <topic>                          # new branch from the latest master
uv run tools/gate.py --fix src/rgl/foo.cpp     # format, compile, and diff one file/header
uv run tools/gate.py                           # full merge-queue check (~1 s, cached)
git commit -am "..." && wbre-pr                # submit; wbre-pr status for the result
```

Master is `origin/master`. `wbre-pr sync` fetches it and rebases your branch;
run it whenever `wbre-pr` says master moved, then re-run the gate.

## Context

- Pseudo-C (reading aid; disassembly is ground truth): `/upstream/build/ghidra/export/` (host: `build/ghidra/export/`), indexed by `index.tsv`.
- `build/units.json`: address, size, symbol, `binding` per function.
- `build/symbols.db`: call graph (`edges`), vtables, PLT names.

```
grep -i rglstring /upstream/build/ghidra/export/index.tsv
sqlite3 build/symbols.db "select distinct printf('%x',src_func), demangled from edges
  join functions on addr = src_func where target_func = 0xdeb710"
```

## Definitions & matching

- **Binding** (`binding` in `units.json`):
  - `weak` → inline in a header (headers compile standalone, include what they use) or template.
  - `global` → out of line in a `.cpp`.
  - none → `static` in its callers' `.cpp`.
- **Start with leaf functions.** Reconstruct neighbours/callers in the same TU so `static` helpers keep their real call-site counts.
- **When a diff remains**, compiler/flags are exact—check in order:
  1. First differing instruction.
  2. Types (widths, signedness, `const`, ref vs ptr) and struct field offsets.
  3. Statement, branch, and loop order.
  4. Binding and TU neighbours (a `static` called once in a file gets inlined).
- **WIP marker**: if a non-matching function is needed in the TU for its callers, mark it `// WBRE_WIP <mangled_sym>: <reason>` (remove once it matches; a `.cpp` still needs >=1 match).

## Rules

- Touch only `src/` and `include/`.
- No asm, `#pragma` (except `once`/`pack`), codegen/optimisation attributes, `NOLINT`, `clang-format off`, or dummy code to dodge optimisations.
- No game binaries, assets, extracted bytes, or Havok (`hk*`).

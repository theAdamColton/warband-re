# Working on warband-re as an agent

Goal: C++ that GCC 5.4.0 compiles to the **same bytes** as `mb_warband_linux` 1.174.

## Loop

In a sandbox (`$SANDBOX` is set; docs/SANDBOX.md):

```
wbre-pr start <topic>                          # new branch from the latest master
uv run tools/gate.py --fix src/rgl/foo.cpp     # format, compile, and diff one file/header
uv run tools/gate.py                           # full merge-queue check (~1 s, cached)
git commit -am "..." && wbre-pr                # submit; wbre-pr status for the result
```

Master is `origin/master`. `wbre-pr sync` fetches it and rebases your branch;
run it whenever `wbre-pr` says master moved, then re-run the gate.

Elsewhere there is no `wbre-pr`: use the same gate commands, and commit or push only when asked.

## Context

Data generated from the binary is in `$WBRE_PATHS_DATA_DIR` (sandbox: `/data`, read-only;
if unset: `build/`). Tools find it themselves.

- `ghidra/export/`: pseudo-C per function (reading aid; disassembly is ground truth), indexed by `index.tsv`.
- `units.json`: address, size, symbol, `binding` per function.
- `symbols.db`: call graph (`edges`), vtables, PLT names.
- `$WBRE_PATHS_REFERENCE_DIR` (sandbox: `/ref/mountandblade-decomp`; if unset: `../mountandblade-decomp`; may be absent): M&B 1.011 Windows decompilation reference (logic, field names, TinyXML/D3D/RGL idioms; 1.174 x86_64 differs in offsets, so disassembly is ground truth).

```
D=${WBRE_PATHS_DATA_DIR:-build}
grep -i rglstring $D/ghidra/export/index.tsv
sqlite3 $D/symbols.db "select distinct printf('%x',src_func), demangled from edges
  join functions on addr = src_func where target_func = 0xdeb710"
```

## Definitions & matching

- **Binding** (`binding` in `units.json`):
  - `weak` → inline in a header (headers compile standalone, include what they use) or template.
  - `global` → out of line in a `.cpp`.
  - none → `static` in its callers' `.cpp`. Functions only: data the binary owns (.bss pools, TLS) is `extern`, never a local copy.
- **Start with leaf functions.** Reconstruct neighbours/callers in the same TU so `static` helpers keep their real call-site counts.
- **When a diff remains**, compiler/flags are exact—check in order:
  1. First differing instruction.
  2. Types (widths, signedness, `const`, ref vs ptr) and struct field offsets.
  3. Statement, branch, and loop order.
  4. Binding and TU neighbours (a `static` called once in a file gets inlined).
- **WIP marker**: if a non-matching function is needed in the TU for its callers, mark it `// WBRE_WIP <mangled_sym>: <reason>` (remove once it matches; a `.cpp` still needs >=1 match).

## Rules

- For matching work, touch only `src/` and `include/`.
- Don't rewrite functions that already MATCH.
- No asm, `#pragma` (except `once`/`pack`), `optimize`/`target` attributes, `NOLINT`, `clang-format off`, or dummy code to dodge optimisations.
- No game binaries, assets, extracted bytes, or Havok (`hk*`).

# Contributing

Set up the tools first: [README.md](README.md#quick-start). Optionally export Ghidra pseudo-C as
a reading aid ([docs/TOOLS.md](docs/TOOLS.md#ghidra-pseudo-c)).

## Match a function

1. **Pick one.** Small leaf functions are the easiest start:

   ```sh
   uv run tools/inspect_fn.py --queue --area rgl --max-size 150
   ```

2. **Read it.** Disassembly with calls, globals, strings and constants resolved:

   ```sh
   uv run tools/inspect_fn.py 0xdeb710
   ```

3. **Write it** in the file where its class or neighbours live. The symbol's binding says where
   the definition goes: `weak` is inline in a header (or a template), `global` is out of line in
   a `.cpp`, and none is a `static` in its callers' `.cpp`.

4. **Compare**, and repeat until it matches:

   ```sh
   uv run tools/gate.py --fix src/rgl/foo.cpp                  # every function in one file
   uv run tools/diff_fn.py src/rgl/foo.cpp some_function       # aligned diff of one function
   ```

5. **Run the whole gate** before you submit: `uv run tools/gate.py`.

When a diff remains, the compiler and flags are already exact, so look at the source. Check in
this order: the first differing instruction; types (width, signedness, `const`, reference or
pointer) and field offsets; statement, branch and loop order; then binding and neighbours in the
file (a `static` called once gets inlined).

## Unfinished functions

If a function doesn't match yet but its callers need it in the same file, mark it:

```cpp
// WBRE_WIP <mangled symbol>: <what differs>
```

It is compiled but not counted or injected. Remove the marker once it matches.

`WBRE_EQUIV` marks older functions that differ in bytes but passed behavioural fuzzing. The list
is frozen in `config/equiv_allowlist.txt`; new ones are rejected. Turning one into a real match is
a welcome contribution: remove its marker and its line in that list.

## Rules

- No inline assembly, `optimize`/`target` attributes, `#pragma` (except `once` and `pack`),
  `NOLINT`, `clang-format off`, or dummy code that only steers the optimiser.
- No game binaries, assets or extracted bytes, and no decompiled Havok code (`hk*`).
- Don't rewrite functions that already match.

## Pull requests

- Source changes: `uv run tools/gate.py` passes.
- Tool changes: `uv run tools/check.py` passes (ruff, ty, clang-format, clang-tidy, pytest).
- State which functions now match.

Automated CI can't check matches without a copy of the game, so please paste the gate's last line
into the pull request.

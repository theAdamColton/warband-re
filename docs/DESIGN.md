# Design

## Goals

1. Reconstruct modifiable C++ for the engine, so that mods and servers that don't work on Linux
   can be diagnosed and fixed, and performance problems can be located.
2. Check every reconstructed function mechanically. Nothing is accepted because it looks right.

The purpose is interoperability and fixing defects in a purchased copy of the game. The
repository holds reconstructed source, headers, tools and tests, plus the third-party code listed
in the [README](../README.md#third-party-code-and-references). It never holds TaleWorlds or Havok
binaries, assets, or bytes extracted from them.

## The binary

| Fact | Value | Consequence |
|---|---|---|
| Version | 1.174, pinned by SHA-256 in `config/target.toml` | the tools refuse any other binary |
| Type | ELF `EXEC`, non-PIE, base `0x400000` | addresses are fixed; hooking by address is simple |
| Compiler | GCC 5.4.0 (Ubuntu 16.04); GCC 4.7.3 for the Havok libraries | one toolchain reproduces all of our code |
| Symbols | linked with `-rdynamic`: 14,472 function symbols, 736 vtables, 753 typeinfos | mangled names give exact classes, methods and parameter types |
| Havok | about 10,100 of those symbols (`hk*`) | out of scope |
| Source paths | 81 `.cpp` paths in assert strings | a guide to the original file layout |

Match flags: `-O2 -std=gnu++11 -fstack-protector-strong -D_FORTIFY_SOURCE=2`. The evidence for
each is in `config/build.toml`.

## Scope

In scope is the non-Havok code in `.text`: the `rgl` engine, the game itself, TinyXML, nv_dds, the
Direct3D-on-OpenGL layer, and template instantiations of game types. Out of scope:

| Component | How it is used |
|---|---|
| Havok 2014.2.0 | called through its exported symbols; headers declare signatures only |
| libstdc++, libgcc, libc | the system's libraries, as in the original |
| SDL2, GLEW, FMOD, Steam | the `.so` files shipped with the game |

The Linux dedicated server is a separate binary and isn't covered.

## Two builds from one source tree

- **Match build**: non-PIC objects with the original flags, used only for comparison.
- **Hook build**: the same source with `-fPIC`, linked into `libwbre.so` and injected into the
  game. `-fPIC` changes the generated code, so this build is never compared.

There is no standalone executable. That would need Havok as a linkable library.

## Function states

| State | Meaning |
|---|---|
| MATCH | same bytes as the original; relocated operands name the same entities |
| EQUIV | bytes differ; same behaviour under emulated fuzzing. Frozen list, no new ones |
| WIP | compiled so that its callers keep real call sites; not counted and not injected |

How a match is decided: [TOOLS.md](TOOLS.md#comparator).

## Symbol database

`tools/symbols.py` needs no disassembler project. Function boundaries come from `.eh_frame`, which
the compiler emits even for unexported statics; names from the dynamic symbol table; `main` and
the static initialisers from `_start` and `.init_array`; the call graph from a disassembly sweep.

- `build/units.json`: address, size, symbol, binding, category and hookability per function.
- `build/symbols.db` (SQLite): the same, plus call edges, vtable slots and data symbols.

## Runtime injection

1. `libwbre.so` is preloaded. Its constructor runs before the game's own static initialisers,
   while the process has one thread. In any process that isn't the game it does nothing.
2. For each entry in a generated table it checks the original bytes, then writes a jump at the
   function's entry point. The jump goes to a trampoline that counts the hit and continues into
   our code.
3. Every caller ends up in our code (direct calls, vtable slots and stored function pointers),
   because the entry point itself is redirected.
4. Our code calls everything else by name. The dynamic linker resolves those names to the game's
   exported symbols.
5. A version script keeps the library's symbols local, so they never interpose on the game's.
6. Functions that are compiled but not injected (WIP) are forwarded to the original.
7. A crash handler writes a backtrace and names the replaced function responsible.

A function can't be hooked if it is shorter than the 5-byte jump, or if something branches into
its first 5 bytes. Copies of a function that the compiler inlined into its callers are not
replaced either: a behaviour change must also be made in those callers.

## Related projects

- [fnv_decomp](https://github.com/momusdigital/fnv_decomp): matching decompilation of Fallout: New Vegas
- [RB3](https://freeqaz.com/projects/rb3): Rock Band 3, with a full-rebuild regression gate
- [momo5502's write-up](https://momo5502.com/posts/2026-10-09-game-decompilation/): verifying an FPS decompilation
- [skyrim-re-toolkit](https://github.com/ByteBard97/skyrim-re-toolkit): layout checks with `static_assert`
- [NVForever](https://github.com/LootJunkieAzza/NVForever): differential testing against the original

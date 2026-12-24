# Known runtime issues

Differences between the game with `libwbre.so` injected and the original, seen in play. Custom
battles start, load and run without crashing.

Both open issues were observed on 5 December 2026 (commit `ad76ecb`) and have not been re-tested
in play since. To narrow one down, see
[RUNTIME.md](RUNTIME.md#finding-the-function-behind-a-bug).

## Follow orders send troops the wrong way

After "Follow me", troops walk off in a different direction. The likely area is orders and AI
movement, or its pathing helpers in `rglAI_mesh` and `rglManifold`.
`rglAI_mesh::get_path_bwn_faces` had two bugs that the equivalence checker missed, so check the
`WBRE_EQUIV` functions there against the disassembly first.

## Arrows drift left of the aim

Fired missiles veer slightly to the left. The bias is constant, which suggests a swapped axis or
sign rather than noise. Look at missile creation in `Mission` and `Agent`, and the vector and
matrix helpers it calls. A swapped sine and cosine in `get_dir_from_orienation_look_dir`, which
also affects missiles, was found after this report.

## Where bugs hide

`WBRE_EQUIV` functions are the first suspects for any difference: they were only checked on
sampled inputs, and several real bugs have passed that check. Start with the ones that run in the
broken scenario (`WBRE_HITS` lists them).

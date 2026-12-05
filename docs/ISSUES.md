# Known runtime issues (libwbre.so vs stock)

Found by playing `build/wbre/libwbre.so` at `ad76ecb`. Repro for 1 is
`uv run tools/e2e.py e2` (screenshots in `build/e2e/runs/e2-*/shots/`; compare
against `e2 --wbre none`). Bisect any of these with
`--env WBRE_DISABLE=<addr|lo-hi|symbol,...>` (see README, loader env table).

Status: custom battle boots, loads and plays without crashing.

## 1. Missing text on the Custom Battle screen (fixed)

Two causes, found by re-enabling hooks in subsets (`WBRE_DISABLE`) and comparing
the screenshot with stock:
- Hooked code called libwbre's *own copy* of unhooked (WIP / demoted) functions
  such as `rglString::next_token_str`, which are known-wrong. The build now
  forwards every such copy to the target's original (`wbre_forwards` table,
  loader patch; `WBRE_NOFORWARD=1` disables it).
- `rglTexture::init_Imp` had the mip-skip condition inverted
  (`(flags & 3) ? lvl : 0` vs the target's `(flags & 3) ? 0 : lvl`), giving
  blurry glyphs. It passed the gate as EQUIV: the checker did not catch an
  argument-only difference of this kind.

`rgl_cur_tick_no` was also a private libwbre copy (now `extern`).

## 2. Army follow orders go the wrong way

"Follow me": troops walk off in a different direction. Likely in the order /
AI movement path (`Agent::do_ai_movement`, `compute_path`) or helpers.
`rglAI_mesh::get_path_bwn_faces` was already wrong twice (stamp handling,
path-collapse indexing; fixed in `ad76ecb`) even though its EQUIV check
passed, so path/face-walk code with partial coverage is the first suspect:
re-read the other `rglAI_mesh` and `rglManifold` pathing functions against
disassembly.

## 3. Fired arrows drift left of the aim

Arrows (missiles) do not fly along the aim direction; they veer a bit to the
left. Not the UI arrows. Likely a vector/matrix/rotation or missile-spawn
direction (aim to velocity) error, or a physics integration step: look at
missile creation in `Mission`/`Agent` shoot code and the shared math helpers
(`rglMatrix_frame`, `rglVec3` normalise/rotate) it calls. A consistent leftward
bias suggests a swapped axis or sign rather than noise.

## Equiv checker sensitivity (fixed)

`init_Imp` showed the checker had false negatives. `tools/equiv.py` now covers:
- stack-passed arguments (7th+ int args) and varargs (compared by value);
- `xmm0:xmm1` (`rglVec3`-style) and `rax:rdx` returns, from a CFG walk back
  from each `ret`; Ghidra prototypes that wrap or have WARNING lines parse;
- rodata/`CSWTCH` tables on pages shared with code (they read as 0 before);
- bool-returning callee stubs return 0/1, so the high bits of a byte
  return don't produce false DIFFs.

Re-running every EQUIV under the new checker found these real bugs (now fixed):
- `init_Imp`: a second inversion (`lvl = flags&0x10000000 ? 7 : degr`);
- `mbnet_socket_create` returned `fd` instead of `bind`'s -1 on failure;
- `Game::compute_number_advantage`: NaN compare polarity (`jb`/`cmovb`).

12 more EQUIVs fail and were demoted to WIP with seed and run number. Most are
probable real bugs, notably `rglQuad::box_min_`/`box_max_` (wrong vector lanes),
`get_screen_pos_from_world_pos`, `check_point_can_see_point`,
`update_battle_size` (off-by-one) and `create_new_world`. Some, such as
`Reset3DEnvironment` and `weapon_mode_available` (a full-width vs. byte
return), may be return-width modelling artefacts. Recheck each with its
recorded seed.

## Notes

- EQUIV functions are only checked on sampled inputs; "passes the gate" does not
  rule out a logic bug. Check first the functions that are hit in the broken
  scenario.
- `simulate_physics` and `create_physics_world` are WIP because the checker
  cannot model TLS relocations (the TLS slots are bound `extern`).

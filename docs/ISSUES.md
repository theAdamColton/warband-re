# Known runtime issues (libwbre.so vs stock)

Found by playing `build/wbre/libwbre.so` at `ad76ecb`. Repro for 1 is
`uv run tools/e2e.py e2` (screenshots in `build/e2e/runs/e2-*/shots/`; compare
against `e2 --wbre none`). Bisect any of these with
`--env WBRE_DISABLE=<addr|lo-hi|symbol,...>` (see README, loader env table).

Status: custom battle boots, loads and plays without crashing.

## 1. Missing text on the Custom Battle screen

Not just "Start". Compared to stock, these labels are blank: Player, Enemy,
Background, Character, Faction, Army Composition, Army Size, Map, Game Type,
the slider values ("34%", "25 men"), the map name and game type in the
selectors, and the **Start** button. These still render: "Back",
"Randomize", faction names, the background description text.

Leads (unverified):
- `create_simple_text(rglContainer_widget*, rglString const&, ffff)` is hit 3x
  on the screen; the blank labels look like simple-text widgets.
- "Start" is blank while "Back" is not, so it may be string lookup
  (`Language_Manager::get_text`, `String_manager::get_string`) or per-widget
  text flags/size/colour (`rglWidget_base::set_text_*`) rather than the font
  path itself.
- Next step: bisect by address range over the functions with hits on that
  screen (`hits.txt`), checking a crop around the Start button.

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

## Notes

- EQUIV functions are only checked on sampled inputs; "passes the gate" does not
  rule out a logic bug. Check first the functions that are hit in the broken
  scenario.
- `simulate_physics` and `create_physics_world` are WIP because the checker
  cannot model TLS relocations (the TLS slots are bound `extern`).

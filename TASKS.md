# 7th Legion engine reimplementation tasks

Source of truth: `legion.exe` 1.00, SHA-256 `efbb2e8c…a9a5b8` (`docs/target-manifest.md`).
Status: `[ ]` pending · `[~]` transcribed, not yet verified · `[x]` verified by a passing
differential check · `[deferred]` out of scope by owner decision.

Each task names the original addresses (filled in as Phase 0 finds them), the files, the
check, and the doc that records the evidence. A task is `[x]` only when its check passes
against the original, the build has no warnings and the regression suite passes. Split a
task that touches more than three to five original routines or more than one session.

## Phase 0 — Reconnaissance, harness and skeleton

- [x] **0.0 Target identity** — installer, executable, imports, debug data, file inventory.
  - **Files:** `scripts/pe_info.py`, `scripts/pe_resources.py`, `scripts/fpo_functions.py`
  - **Docs:** `docs/target-manifest.md`
- [x] **0.1a CRT RNG** — 0x49c530 and 0x49c540 in `source/core/random.cpp`.
  `check-rng` compares every result and state. See `docs/memory-map.md`.
- [x] **0.1b Table RNG** — 0x40c9e0, 0x40ca00, 0x40ca30, 0x40ca60
  and 0x40ca90 in `source/core/random.hpp` and `random.cpp`.
  `source/core/game_tables.cpp` reads the random, sine and cosine tables.
  `check-tables` matches all three tables, 4096 draws, both cursors and
  the unchanged CRT state. See `docs/memory-map.md` and `docs/qemu-probe.md`.
- [x] **0.1 Disassembly and memory map** — disassembly seeded with the FPO function table;
  label the static C runtime (`rand`/`srand` and state, `malloc`/`free`, maths), libjpeg,
  the XM player and the socket code; `WinMain`, the window procedure, the main loop and
  its timer; the global tables in `.data` (map layers, units, buildings, players, sprites).
  - **Docs:** `docs/memory-map.md`
  - [FPO survey and global index](docs/executable-survey.md).
    `check-executable-survey` runs the PE's heap, arithmetic, window timer
    and JPEG construction paths with scripted imports.
  - Window forwarding and 50 ms mission loop traced in `docs/memory-map.md`.
    Scripted tick and message comparisons pass in `check-mission-loop` (3.8a).
- [x] **0.2 Data format survey** — `BIM`, `COL`, `SMP`, `WS1` (`VWS1`), map layers
  (`MAPT/MAPO/MAPL/MAPOVL/MAPCT/MAPCX/MAPCY`), `.dat`/`.bin` tables, `Missions.ini`,
  `.AI` scripts, `gene.gp`, `GameText.txt`, the `RAW` resource, `save%d.sav`.
  - See [installed data](docs/data-formats.md), [resource and text
    evidence](docs/executable-survey.md) and [save format](docs/save-format.md).
    No game consumer of `gene.gp` was identified. Slot implementation is 4.5.
- [x] **0.3a QEMU RNG smoke** — `checks/probe.py`, `checks/probe.s`, `checks/verify.cpp`.
  Verified the tick seed block at 0x450dee and named import trap. Files staged only.
- [x] **0.3b Mission map probe** — `checks/map.s` runs the 0x402ae0 prefix with
  installed Map and Difficulty entries. See 2.1 for full placement coverage.
- [x] **0.3 Bare-metal QEMU probe** — maps `legion.exe`, zeroes `.data`'s tail, loads a map
  and mission, stubs reached imports, traps the rest by name, reports through `0xe9`.
  - **Checks:** `check-rng` scans the zero tail, verifies the GetTickCount trap
    and compares 1280 draws. `check-map`, `check-startup` and `check-loading`
    use the same image builder through installed mission data and InitGame return.
  - **Docs:** `docs/qemu-probe.md`
- [x] **0.4 Original runtime reference** — the owner selected static
  analysis and bare-metal QEMU in place of a Windows capture. The
  [G11 run](docs/live-loop-plan.md) records 1,200 PE frames from mission
  selection. See [environment limits](docs/target-manifest.md#runtime-reference).
- [x] **0.5a Build and headless checks** — `scripts/build-sdl3.sh`, `check-rng`,
  `core-headers` and standalone `LEGION_SDL3=OFF` build.
- [x] **0.5 Build skeleton and gates** — CMake: `legion_core` (C++20, no SDL) and the SDL3
  executable; `scripts/build-sdl3.sh` (warnings fail the build); `--verify-diff`; a check
  that the core includes no SDL or OS headers. A window showing one `BIM` sprite with its
  `COL` palette.
  - **Status:** `source/sdl3/main.cpp` presents the verified logo. `window-logo`
    and `window-mission` read back every SDL dummy surface in RGB565. The
    available environment has no physical display for a visual check.

## Phase 1 — Assets and data tables

- [x] **1.1a Menu logo on RGB565** — `source/core/sprite.cpp`, `checks/assets.s`,
  `check-assets`. Palette at 0x47543d and sprite call at 0x476d3f, including
  clipping and shadow comparisons. See `docs/data-formats.md` and `docs/qemu-probe.md`.
- [x] **1.1b RGB565 mission palettes** — 0x4970f0, 0x496ea0, 0x496d20,
  0x496de0 and 0x497ec0 in `source/core/mission_palette.cpp`.
  `check-mission-palette` compares all 16 banks and 65536 pixel pairs
  including synthetic boundary colors. See `docs/data-formats.md`.
- [x] **1.1 Sprites, palettes and bitmaps** (`BIM`, `COL`, `BMP`) — pixel-exact (`check-assets`).
  `source/core/bitmap.cpp` implements 0x497270 and 0x49ab20. All six
  installed BMPs match from a nonzero background, including the skipped
  top row and retry path. See [bitmaps](docs/data-formats.md#opening-and-credit-bitmaps).
- [x] **1.2 Maps** — all seven layers into byte-backed tables (`check-map`).
  - **Files:** `source/core/map.cpp`, `source/core/files.cpp`, `checks/map.{s,py,cpp}`.
  - **Evidence:** 0x402c45–0x402d93 and 0x408360, all 48 installed maps, including
    mixed-case map 12. See `docs/data-formats.md` and `docs/qemu-probe.md`.
- [x] **1.3a Campaign map selection** — `source/core/mission.cpp`, 0x402ae0 through
  0x402d93, both campaigns 1–15 and the 0x402c07 fallback from 16 to 1.
  `check-map` supplies installed profile integers and the missing key default.
  See `docs/data-formats.md` for the limits of this check.
- [x] **1.3b Installed GameText.txt** — 0x450cb0, `source/core/game_text.cpp`.
  `check-map` matches all 1024 rows including fallback tails. See `docs/data-formats.md`.
- [x] **1.3c Campaign AI placement files** — 0x4040f8–0x404911
  in `source/core/ai.cpp` and `game_tables.cpp`. `check-ai` compares
  3200 dispatches across all 42 installed map scripts plus seven
  synthetic calls. See [Campaign AI placement files](docs/data-formats.md#campaign-ai-placement-files).
- [x] **1.3d Alternate campaign entry** — 0x40db5d, 0x403350 and
  0x404a1e. `check-jive-loop` follows the key chord through loss and
  retry. `check-jive-orders` checks text, mission selection and the
  [G13 placement cycle](docs/memory-map.md#alternate-g13-placement-cycle).
  The observer stops the comparison after a repeated cycle. Play keeps
  the original search.
- [x] **1.3 Missions, game text and AI scripts** — `Missions.ini` (and `jivmis.ini`),
  `GameText.txt`, `Jivtext.txt` and `.AI`. `check-language` follows the
  selector at 0x40db5d and the four original profile builders. `check-map`
  and `check-startup` cover both installed languages. See [alternate
  text](docs/executable-survey.md#alternate-text-and-missions). No PE
  reader was found for `gene.gp`. Its purpose remains unknown.
- [x] **1.4a Game rules and dependencies** — 0x402390, 0x4716e0
  and 0x471380 in `source/core/game_tables.cpp`. `check-tables` compares
  `stuff.dat` overrides, editor addresses, `depend.dat`, `vdepend.dat`
  and `build.dat` against the installed executable and two edge cases.
  See `docs/data-formats.md` and `docs/qemu-probe.md`.
- [x] **1.4b Mission offset tables** — 0x40f743–0x40f94e, 0x408360,
  `source/core/game_tables.cpp`, `checks/offsets.s`. The progress-suppressed
  path matches the lookup and six tables with installed and short files.
- [x] **1.4 Static tables** — `num*/nuc*.dat`, `exptab.bin`, offset tables.
  `source/core/networks.cpp`, `checks/networks.s`, 0x477c00, 0x477f10,
  0x477dd0. `check-tables` compares the startup pair at 0x45106d
  including all weights, bias nodes and the missing-weight path.
  See `docs/data-formats.md` and `docs/qemu-probe.md`.

## Phase 2 — Mission start (gate 1)

- [x] **2.1a Decode and prepare map** — `source/core/map_start.cpp`, 0x438f50,
  0x421740, 0x421660 and 0x402d94–0x402e06. `check-map` compares both snapshots
  and five grids. See `docs/data-formats.md`.
- [x] **2.1b Campaign terrain and coordinate tables** — `source/core/mission.cpp`,
  0x402e07–0x402fd7, 0x46e1f0 and 0x4463d0. `check-map` covers 30 campaign
  loads with persistent RNG and cycle. See `docs/data-formats.md`.
- [x] **2.1c Campaign briefing reads and map object scan** — 0x402fd8–0x403346,
  `source/core/mission.cpp`, `checks/map.s`, `check-map`. See `docs/data-formats.md`
  for the profile adapter boundary. The timed display is covered in
  4.4a and 4.4c. Native Windows profile parsing remains unknown.
- [x] **2.1d Post-briefing reset** — 0x40f504–0x40f742, 0x407ec0,
  `source/core/objects.cpp`, `checks/mission_reset.s`. `check-mission-reset`
  compares 180 unit records, counters, RNG state and the first progress
  increment. See 2.1q for the visible path. See `docs/memory-map.md`.
- [x] **2.1e Offset loads and pool initialization** — 0x40f743–0x40fbfe,
  0x467d80, `source/core/mission_start.cpp`, `check-mission-reset`.
  Both passes compare 6867 pool records and all 21 main cursor draws
  through their stored results. See `docs/qemu-probe.md`.
- [x] **2.1f Clear mission records** — 0x40fbff–0x40ff3f,
  `source/core/mission_start.cpp`, `checks/mission_reset.s`.
  `check-mission-reset` compares all 800 buildings, 180 units, 13 large records and five
  grids with progress drawing suppressed. See `docs/memory-map.md`.
- [x] **2.1g Fresh mission COL and XFD** — 0x40ff40–0x410181,
  0x4081a0, 0x407fa0, 0x493b60 and 0x408360. `check-mission-palette`
  compares the scripted time, log, loose files, allocation and reuse
  with progress suppressed. See `checks/mission_palette.s` and
  `docs/qemu-probe.md`. See 4.5 for loading slots. The CD drive
  fallback on missing files lies outside the supplied installation.
- [x] **2.1h Installed terrain banks at res=0** — 0x410206–0x4103b3,
  0x4081a0 and 0x408730, `source/core/tiles.cpp`. `check-tiles` matches
  all four banks and the three terrain 3 troop files. See
  `docs/data-formats.md` and `docs/qemu-probe.md`.
- [x] **2.1i Reduced terrain banks at res=1** — `check-tiles` matches
  all four banks. For TILES2.BIM compare 0x408835 at both the file and
  8 MiB arena limits, then compare the entire conversion with a controlled
  96 MiB mapping. See [controlled mappings](docs/qemu-probe.md#reduced-graphics-with-controlled-mappings).
- [x] **2.1j Panel, fog and font loads** — 0x4103c5–0x41081e, 0x408480
  and 0x495ae0 in `source/core/panels.cpp`. `check-panels` compares
  the fog image and 13 banks with progress drawing suppressed.
  See `docs/data-formats.md` and `docs/qemu-probe.md`.
- [x] **2.1k Pointer, card, rank and icon banks** — 0x41081f–0x410e04
  in `source/core/panels.cpp`. `check-panels` compares 19 more banks
  including all four side and terrain icon choices. See `docs/memory-map.md`.
- [x] **2.1l VCLZ mission graphics** — 0x408253, 0x408339 and 0x475120
  in `source/core/sprite.cpp` and `mission_palette.cpp`. `check-panels`
  compares SPIDER.BIM and the dictionary. See `docs/data-formats.md`.
- [x] **2.1m Graphics before overlay setup at res=0** —
  0x410e05–0x41324d in `source/core/panels.cpp`. `check-panels` compares
  109 more pointer slots and all loaded bytes across four terrains.
  See `docs/memory-map.md` and `docs/qemu-probe.md`.
- [x] **2.1n Reduced graphics at res=1** — `check-panels` matches
  the original failure path, including the first GUNANIM.BIM overread
  at 0x4084d1, subsequent arena modifications and the first unmapped
  pair at 0x4085d8 or 0x4085e0. This does not make res=1 playable.
  See [controlled mappings](docs/qemu-probe.md#reduced-graphics-with-controlled-mappings).
- [x] **2.1o Overlay tables and banks** — 0x4131a8–0x41354f with
  0x4b5658 set to one in `source/core/panels.cpp`. `check-panels`
  matches the full res=0 path and isolated overlays at both resolutions.
  See `docs/memory-map.md` and `docs/qemu-probe.md`.
- [x] **2.1p First loading bar before presentation** — 0x40f530–0x40f598,
  0x494850 and 0x497290 in `source/core/loading_display.cpp` and `sprite.cpp`.
  `check-mission-reset` compares six first RGB565 frames and the null-surface
  path. See `docs/memory-map.md` and `docs/qemu-probe.md`.
- [x] **2.1q Loading flips through record clears** — 0x494060, 0x450bf0,
  0x416f60, 0x493f20 and the null-list branch of 0x496140 in
  `source/core/loading_display.cpp`. `check-mission-reset` compares 48
  presented frames, cursor samples and stage order. See `docs/qemu-probe.md`.
- [x] **2.1r Visible graphics loading** — 0x40ff40–0x413554 in
  `source/core/panels.cpp`. `check-loading` compares both 51-draw
  branches, allocation order, contents and progress through draw 65.
- [x] **2.1s Sound-disabled loading** — 0x413554–0x414d8d in
  `panels.cpp` and `mission_effects.cpp`. All 78 effect entries,
  cleared handles, log wrap and redraws match in `check-loading`.
- [x] **2.1t Mission shades** — 0x414d8e–0x414e7d in
  `mission_palette.cpp`. `check-loading` compares tint, all 65
  shade tables and the frame at draw 70. See `docs/data-formats.md`.
- [x] **2.1u Mission screen transition** — 0x414e7e–0x4152b5 in
  `panels.cpp` and `loading_display.cpp`. Both scripted modes match
  on waits, cursor polls, palette shift, screen state and four flips.
- [x] **2.1v Single-player variables** — 0x4152b6–0x4156ca in
  `mission_start.cpp`. `check-loading` compares sparse writes, tile
  bands, clock seed and initial 8×8 table.
- [x] **2.1w Deck shuffle** — 0x4156cb–0x415784 in `mission_start.cpp`.
  `check-loading` compares the persistent deck, both RNG cursors and
  deck indices across two starts. See `docs/memory-map.md`.
- [x] **2.1x Opening hands** — 0x415785–0x415d3d in
  `source/core/mission_start.cpp` and `game_tables.cpp`. `check-loading`
  compares both asset paths and eight isolated deals, including all
  presets, cursor wrap, exclusions, substitutions and duplicate counts.
  See [Opening hands](docs/memory-map.md#opening-hands).
- [x] **2.1y Team defaults** — 0x415d3e–0x415ea2 in
  `source/core/mission_start.cpp` and `game_tables.cpp`. `check-loading`
  compares team arrays, campaign table writes and signed difficulty
  boundaries. See [Team defaults](docs/memory-map.md#team-defaults).
- [x] **2.1z Team initialization** — 0x415ea3–0x416347 in
  `source/core/mission_teams.cpp`. `check-loading` compares six setups,
  name suffixes, team fields, allowance consumption and the 8×8 matrix.
  See [Team initialization](docs/memory-map.md#team-initialization).
- [x] **2.1aa Team tables and preliminary amounts** — 0x416348–0x4166c0
  in `source/core/mission_teams.cpp`. `check-loading` compares 80 more
  draws, sparse resets, scaled player amounts and both cursors.
  See 2.1ae for profile overrides and `docs/memory-map.md` for evidence.
- [x] **2.1ab Rules during visible loading** — 0x4166c1–0x4166df,
  0x40c310 and 0x402390 in `source/core/game_tables.cpp`.
  `check-loading` compares the tables after both consecutive loads.
  See [Visible mission loading](docs/qemu-probe.md#visible-mission-loading).
- [x] **2.1ac First single-player command update** — 0x4166e0–0x416906,
  0x4010d0 and the empty single-player path of 0x401930 in
  `source/core/mission_commands.cpp`. `check-loading` compares sparse
  queue resets, history, packet and log on both routes. See
  [First single-player command update](docs/memory-map.md#first-single-player-command-update).
- [x] **2.1ad Mission profiles and technology** — 0x403350–0x40366a
  in `source/core/mission.cpp` and `game_tables.cpp`. `check-loading`
  compares section selection, initial RNG draws, map, difficulty
  and availability for 39 installed sections and four extra cases.
  See [SetupMission](docs/memory-map.md#setupmission-profile-and-positions).
- [x] **2.1ae Objectives, triggers and profile cash** — 0x40366b–0x4039e8
  in `source/core/mission.cpp`. `check-loading` compares trigger arrays,
  technology overrides, all eight balances and AI timers before
  placement. See 2.1ao for the balances after placement.
- [x] **2.1af Starting positions and camera** — 0x4039e9–0x403d6e
  in `source/core/mission.cpp`. `check-loading` compares position
  selection, shuffle, copied slots, camera, team count and RNG state
  on 45 calls. See [probe coverage](docs/qemu-probe.md#setupmission-profile-comparison).
- [x] **2.1ag Team member links** — 0x467bd0 in
  `source/core/vehicles.cpp`. `check-startup` compares the free list,
  mixed and per-kind links, counters and timers on eight direct calls
  and the startup unit path. See [Team member links](docs/memory-map.md#team-member-links).
- [x] **2.1ah Immediate starting units** — 0x424c20–0x425816 with
  0x71667c and 0x6e5a60 zero in `source/core/vehicles.cpp`.
  `check-startup` compares 324 placed units and twelve additional
  calls. See [immediate creation](docs/memory-map.md#immediate-creation),
  3.4a for production and 3.7a for type 166. Power-ups use team 9991
  through command 2. No campaign call using that team to create an
  ordinary unit directly at 0x4250fd has been identified.
- [x] **2.1ai Player vehicle placement** — 0x403d6f–0x4040f7 in
  `source/core/mission.cpp` and `game_tables.cpp`. `check-startup`
  compares all 30 campaign sections and nine scripted M sections
  including the additional base cases in 2.1an. See
  [Starting vehicles](docs/qemu-probe.md#starting-vehicles).
- [x] **2.1aj Unit-only AI layouts** — 0x404116 through 0x404911
  including 0x424c20 at 0x404801 in `source/core/ai.cpp` and
  `vehicles.cpp`. `check-startup` compares 119 additional units in
  G8, G11, G14, B5 and B10.
  See [Campaign AI dispatch](docs/qemu-probe.md#campaign-ai-dispatch).
- [x] **2.1ak Building slot reservation** — 0x420180–0x420234 in
  `source/core/buildings.cpp`. `check-startup` compares eight direct
  calls including exhaustion on shared and partitioned tables. See
  [Building slot reservation](docs/memory-map.md#building-slot-reservation).
- [x] **2.1al Immediate startup buildings** — 0x421d40 through
  0x42322f with 0x4adb30 set, mode zero and queue disabled.
  `source/core/buildings.cpp` and `game_tables.cpp`. `check-startup`
  compares 50 direct cases including both sides and all 23 types.
  See [Building placement cases](docs/qemu-probe.md#building-placement-cases).
- [x] **2.1am Integrated campaign AI layouts** — 0x404116–0x404911,
  `source/core/ai.cpp`, `buildings.cpp` and `vehicles.cpp`. All 30
  installed sections through the layout close, including the four
  [team 99 calls](docs/memory-map.md#team-99-in-g-mission-4).
  `check-startup` compares 2238 buildings and 224 additional units.
- [x] **2.1an Initial M bases** — 0x403ef0–0x403f84 in
  `source/core/mission.cpp` and `buildings.cpp`. `check-startup`
  compares 12 bases with three players and up to six teams,
  including the variant-two bypass. See
  [Starting vehicles](docs/qemu-probe.md#starting-vehicles).
- [x] **2.1ao AI starting vehicles and balances** — 0x404912 through
  RET at 0x404d3a, `source/core/mission.cpp` and `ai.cpp`.
  `check-startup` compares the complete SetupMission return on 39
  installed sections, including all seven layers, team rows,
  availability, cash and difficulty. See
  [SetupMission return](docs/qemu-probe.md#setupmission-return).
- [x] **2.1ap Placement after visible loading** — 0x416907 through
  0x41690f, `source/core/mission.cpp`. `check-loading` compares M3 and
  G3 with the existing scripted graphics settings, sound disabled,
  decoded map layers and retained mission state. See
  [SetupMission return](docs/qemu-probe.md#setupmission-return).
- [x] **2.1aq Initial radar map** — 0x416910–0x4169fd and
  0x46e387–0x46e87d, `source/core/mission_start.cpp` and
  `game_tables.cpp`. `check-startup` compares both radar grids and
  the visibility copy across all 39 installed sections. `check-loading`
  also checks the log. See [Startup radar comparison](docs/qemu-probe.md#startup-radar-comparison).
- [x] **2.1ar Startup input history** — 0x4169fe–0x416c0e,
  0x406000, 0x406140, 0x406280 and 0x4062e0 in
  `source/core/mission_input.cpp`. `check-loading` compares M3 and
  G3 display and input state with scripted polls and 0x5474a8 zero.
  See [Startup input comparison](docs/qemu-probe.md#startup-input-comparison).
- [x] **2.1as New mission return** — 0x416c0f–0x416d81 in
  `source/core/mission_start.cpp`. `check-loading` compares the
  reset arrays, time, flags, signed quotient, log and AX for slot -1.
  See [Startup input and return](docs/memory-map.md#startup-input-and-return).
- [x] **2.1 Mission start-up** — map, terrain block set, start cash, AI bases, start
  units, tech level. **Gate:** `check-startup` matches all units, buildings, players and
  map layers on missions of both sides, each terrain, and an indoor mission.
  Verified for 30 campaign and nine multiplayer sections, including
  G1, G2, G4 and indoor G8. See [SetupMission return](docs/qemu-probe.md#setupmission-return).
  The combined loading comparison uses sound off and scripted input.

## Phase 3 — Simulation

- [x] **3.1a Ground path search** — 0x438fb0 and 0x439a00 in
  `source/core/ground_path.cpp`. [111 searches](docs/qemu-probe.md#ground-path-comparison)
  compare the complete unit and work row through 1,575 calls including
  path exhaustion, occupied tiles, influence and a 299-cell route.
- [x] **3.1b Ground movement** — orders 1, 2, 5 and 6, the waypoint,
  turn and obstruction paths through 0x44e8d0. [2,208 calls](docs/qemu-probe.md#ground-motion-comparison)
  include yielding, indoor terrain, speed, walls and the X=0 branch.
  See 3.3e for the firing routine.
- [x] **3.1c Wounded retreat** — 0x45647f, 0x43c0c0 and 0x43d000 in
  `retreat.cpp`. [Weapon comparisons](docs/qemu-probe.md#weapon-comparison)
  cover both passes, obstruction, direction ties and remembered cells.
- [x] **3.1d Carrier movement and passengers** — 0x452f30 and 0x457740
  in `carrier.cpp`. [2,140 comparisons](docs/qemu-probe.md#carriers-and-pickups)
  include altitude, approach, passenger positions and truck path search.
- [x] **3.1e Kept orders and blocked destinations** — 0x423f70 and
  0x424460. [Kept-order tests](docs/qemu-probe.md#extended-campaign-orders)
  compare unit records when pixel coordinates index adjacent tables.
- [x] **3.1f Wide vehicles at the boundary** — 0x451b00, 0x452ba3
  and 0x452bba in `mission_step.cpp`. [1,280 comparisons](docs/qemu-probe.md#orders-at-the-map-edge)
  check occupied and free neighbors, altitude, both sides of the grid
  and writes visible to the editor and the AI.
- [x] **3.1 Movement and pathfinding** (including blocked-path behaviour, readme 10–11).
- [x] **3.2a Selection and unit orders** — 0x45f3a0, 0x460680, 0x4626b0,
  0x464ee0 and 0x463550 in `player_controls.cpp`. The [player comparison](docs/qemu-probe.md#local-player-comparison)
  covers 558 selection and 545 order inputs including groups, the command
  menu, modifiers, abilities and indoor weapon changes.
- [x] **3.2b Mobile base and drag deployment** — 0x45fcb0, 0x421d40,
  0x465940 and 0x465f30. The [G1 construction replay](docs/qemu-probe.md#construction-comparison)
  covers refusal, movement, a new HQ, power, factory and unit production
  from a drag to the destination.
- [x] **3.2c Empty Shift selection** — [G1 and B1 replays](docs/qemu-probe.md#shift-drag-and-chat)
  reproduce the previous draw pass's saved EDI at 0x460f10 and the
  resulting selection reads into 0x6df1b0.
- [x] **3.2d Kept orders outside the terrain table** — 0x4241c2 in
  `unit_update.cpp`. `check-order-alias` now covers 304 destinations.
  The [profile replays](docs/qemu-probe.md#orders-with-varied-settings)
  reach aircraft in G9, command words in G13 and padding in B4.
- [x] **3.2 Orders, selection groups and deployment** (mobile base, build-and-drag deploy).
- [x] **3.3a Type 29 active targets** — 0x45b7ea, 0x45b96e, 0x429cd0,
  0x429de0 and the single-player path without an attacker at 0x42bd90
  in `source/core/objects.cpp`. `check-objects` compares 41 target passes
  and 222 allocations. See `docs/memory-map.md` and `docs/qemu-probe.md`.
- [x] **3.3b Emplacements** — 0x45a520 action zero in `emplacement.cpp`.
  [506 callbacks](docs/qemu-probe.md#emplacement-comparison) cover acquisition,
  both forms of turning, allocation, velocity, sight and sound.
- [x] **3.3c Shot travel, impact and damage** — draw callbacks 0x42fac0
  and 0x42fda0, target checks 0x42a140 and 0x4308f0, damage at 0x42bd90,
  command 14, kill credit and rewards in `projectile.cpp`, `damage.cpp`
  and `object_frame.cpp`. [1,306 cases](docs/qemu-probe.md#projectile-comparison)
  cover direct hits, splash, shields, promotions, neutral rewards and floating labels.
- [x] **3.3d Unit destruction and removal** — 0x42d420, 0x4210c0 and
  0x4678d0 in `removal.cpp` and the command 11 unit path. The
  [258 cases](docs/qemu-probe.md#unit-removal-comparison) compare selection,
  orders, linked members, alerts, effects, terrain and replacement units.
- [x] **3.3e Attack orders and firing** — 0x455f6b, 0x43efb0 and 0x43e280
  in `unit_update.cpp` and `weapon.cpp`. [1,302 cases](docs/qemu-probe.md#weapon-comparison)
  include both sides, scatter, cooldown, salvoes, pursuit, withdrawal and
  detonation. The shot update and drawing comparison covers 1,164 more.
- [x] **3.3f Silo missiles and beam impacts** — 0x45d4b0 and 0x42f570
  in `object_frame.cpp`. [1,094 comparisons](docs/qemu-probe.md#missiles-beams-and-flags)
  cover launch, acceleration, descent, splash and the draw-time collision.
- [x] **3.3g Overruns, mines and cloaking** — 0x454690 in `unit_update.cpp`.
  [1,149 contacts](docs/qemu-probe.md#ground-contact-and-delayed-blast-damage)
  cover neighbour checks, armour, speed, damage and the two sound calls.
- [x] **3.3h Queued area damage** — 0x45b5a0, 0x42bd90 and 0x445d11.
  The [blast comparison](docs/qemu-probe.md#ground-contact-and-delayed-blast-damage)
  checks 240 passes, 194 received hits and the complete B3 frame 4,619.
- [x] **3.3i Missed shots west of the map** — 0x42a6f7 in
  `unit_update.cpp`. [792 shots](docs/qemu-probe.md#shots-and-indoor-selection)
  check the signed terrain offset through the team counts, selection
  bank pointer and padding. All twelve deliberate changes were detected.
- [x] **3.3j Projectile reads into the options thumbnail** — 0x42a6f7.
  [Two G6 replays](docs/memory-map.md#terrain-reads-in-varied-campaigns)
  reach the thumbnail and live team balances. `check-stray-shots` now
  covers 924 cases.
- [x] **3.3k Burning figures on the map edge** — 0x45ef72 in
  `object_frame.cpp` and `unit_update.cpp`. [G13 at frame 26](docs/memory-map.md#burning-figures-at-the-east-edge)
  and `check-fragments` exercise individual bytes of nine sprite
  pointers. `check-map-editor` covers the initial zero values.
- [x] **3.3l Shots crossing the sent message** — 0x42a6f7 and
  0x465744 in `unit_update.cpp`. [B4-message](docs/memory-map.md#terrain-reads-in-varied-campaigns)
  reaches byte 8 on frames 2,613–2,614. `check-stray-shots` includes
  1,212 cases and 168 orders across 101 addresses.
- [x] **3.3 Combat, weapons and damage** (guns, rays, missiles, overruns, emplacements,
  kill credit rules, readme 1).
- [x] **3.4a Factory production** — 0x459a80, 0x4245c0 and the command 2
  path through 0x424c20 in `mission_step.cpp` and `vehicles.cpp`.
  [165 factory cases](docs/qemu-probe.md#factory-comparison) check unit
  limits, exit coordinates, reservations, orders, upgrades and missiles.
- [x] **3.4b Building repairs** — 0x458b40 in `mission_step.cpp`.
  [140 callbacks](docs/qemu-probe.md#building-service-comparison) compare
  unit health, orders, credits and completion messages.
- [x] **3.4c Demolition** — 0x4207a0, 0x420240 and 0x42ccc0 in
  `demolition.cpp`. [450 cases](docs/qemu-probe.md#demolition-comparison)
  include the queued and direct paths, wall neighbours, rubble, light,
  building counts, messages, sound sources and effects.
- [x] **3.4d Building controls and orders** — 0x461750, 0x464ad0,
  0x4644c0 and the two production strips in `building_controls.cpp`.
  S115–120 verify messages 8, 9 and 10. Includes repair, demolition,
  pause, resume, rally, upgrades and silo launch through object creation.
- [x] **3.4e Ore transport** — mine and refinery choice, pickup, unloading
  and the pad fallback at 0x452f30. See 3.1d for the callback comparison.
- [x] **3.4f Building updates and ore delivery** — all 13 nonzero
  building update addresses. [463 cases and a G1 replay](docs/qemu-probe.md#ore-and-building-updates)
  check extraction, reserves, deposits, selling, removal, craters and production.
  The [economy pass](docs/memory-map.md#economy-pass) runs in `check-mission-step`.
- [x] **3.4 Economy and building** (cash, budget allotment, power, unit cap, demolition).
- [x] **3.5a Card actions and reports** — 0x445c3f through 0x441ec0
  in `battle_cards.cpp` and `mission_step.cpp`. [489 cases](docs/qemu-probe.md#battle-card-comparison)
  cover all 53 IDs, all Joker results in both player modes, selection,
  immunity, team changes, wall damage and the two deck substitution rules.
- [x] **3.5b Playing a hand** — G2, G4 and B3 use all five preset cards.
  See 4.2c and 4.3e for the screen and input comparisons.
- [x] **3.5 Battle cards** (effects, colours and player-count differences
  such as Doom Fist). Network transport remains deferred under 5.6.
- [x] **3.6a AI bases** — 0x447d80 and 0x448e00. [216 calls](docs/qemu-probe.md#computer-bases-and-team-display)
  cover both placement modes. Mission step S33 continues through base creation.
- [x] **3.6b AI card play** — [1,379 hands](docs/qemu-probe.md#computer-card-selection)
  at 0x44da70 include all 53 cards and competing targeted cards at 0x44da10.
- [x] **3.6c Campaign AI** — [42 installed scripts](docs/qemu-probe.md#campaign-ai-dispatch),
  the turn routines in 3.8k and the [extended replays](docs/qemu-probe.md#extended-campaign-orders)
  through mixed building and unit lists. See 5.6 for network play.
- [x] **3.6d AI search at the map edge** — 0x448730 in `mission_step.cpp`.
  [220 searches](docs/qemu-probe.md#ai-sites-at-the-map-edge) cover the
  y clamp and the adjacent HUD, ownership and macro fields read in B11.
- [x] **3.6 Computer players and AI scripts.**
- [x] **3.7a Reinforcements and mission ending** — 0x418486, 0x41bc6d,
  0x417de6 and 0x445dd8. `check-mission-step` [S91–114](docs/qemu-probe.md#mission-end-comparison)
  cover the countdown, exit orders, the six reinforcement rows and both
  sides of the self-destruct command.
- [x] **3.7b Mission outcome handoff** — 0x41d217 through 0x45165b in
  `mission_flow.cpp`. [Thirteen QEMU cases](docs/qemu-probe.md#mission-transitions)
  cover both sides, loss, next mission, last win, slot, quit and exit.
  `check-next-loop` follows the final victory tick into G12, G5 and
  B2. All 28 nonfinal transitions matched through 120 frames of the
  next mission. `check-restart-loop` covers the same-process restart.
- [x] **3.7c Flag capture** — 0x45f080 in `object_frame.cpp`.
  `check-special-effects` covers the four base tiles, the owner nibble,
  pickup, return and both signs of the mission result at 0x9e2d84.
- [x] **3.7d Mission results and ranks** — `check-mission-step` S10–17
  covers HowToWin values 0 through 6, escort loss and the mode override.
  See 3.3c for attribution and 4.2d for the displayed totals.
- [x] **3.7e Defeat and retry from launch** — `check-launch-loop`
  carries the original menu state from 0x4515a7 into 0x4515e9.
  G1 and B1 reach natural losses on iterations 3,157 and 3,464.
  [Both retries](docs/qemu-probe.md#defeat-and-retry) match through
  120 more frames after clearing the old queue in `MissionRuntime::start`.
- [x] **3.7f Victory from player orders** — 0x418299, 0x4185df,
  0x41a6e1 and 0x41c733 in `mission_step.cpp`. [Two B10 routes](docs/qemu-probe.md#victory-through-player-input)
  reach the exit at pickup point G. `check-victory-loop` follows all
  2,493 frames, the clip and 120 B11 frames through SDL. See also 5.2s.
- [x] **3.7g Initial single-player deal** — 0x45128c, 0x40b8d0 and
  0x41582e. [Two initial teams](docs/memory-map.md#single-player-setup-before-the-deal)
  in `mission_runtime.cpp`. `check-boot-loop` and `check-launch-loop`
  compare the first checksum and the natural losses respectively.
- [x] **3.7 Win and loss** (`HowToWin`), rank and kills, reinforcements.
- [x] **3.8a Mission scheduler iteration** — 0x41d0a7–0x41d209, 0x492b70,
  0x492ba0, 0x492bf0 and 0x492c00 with surface 0x4d7de0 zero in
  `source/core/mission_loop.cpp`. `check-mission-loop` compares eight
  scripted iterations: ticks, catch-up steps, message polls, run-word
  exits, queue rotation and the 64-slot text history. 0x416fe0 is a
  probe callback. See
  [Mission loop and window dispatch](docs/memory-map.md#mission-loop-and-window-dispatch).
- [x] **3.8b Key check without options** — 0x41c860 except the
  single-player options screen at 0x41c8ef, in `check_keys`,
  `source/core/mission_loop.cpp`. `check-mission-loop` runs the original
  and compares the baseline reset, multiplayer pause toggle, flags and
  history. See [Key check](docs/memory-map.md#key-check-after-each-iteration).
- [x] **3.8c Single-player step prefix** — 0x416fe0–0x41731e with
  0x450bf0, 0x4011a0 and 0x401d30 in `source/core/mission_step.cpp`.
  `check-mission-step` compares four scenarios: cursor poll, effect
  delays, window wait, frame tables, checksum mismatch and history.
  For the display restore at 0x4170a2 see 4.3d. Network frames
  remain deferred. See
  [Simulation step prefix](docs/memory-map.md#simulation-step-prefix).
- [x] **3.8d State checksum** — 0x435fb0 and 0x446400 in
  `source/core/state_checksum.cpp`, stored by 0x401de3 on every 32nd
  frame. `check-state-checksum` compares four hashed-memory scenarios
  with 0 to 180 units and 0 to 100 buildings; `check-mission-step`
  covers the store. See [State checksum](docs/memory-map.md#state-checksum).
- [x] **3.8e Economy pass** — 0x41731e..0x41781c in `economy_pass`,
  `source/core/mission_step.cpp`, with CRT sprintf and strncmp in
  `source/core/crt_format.cpp`. `check-mission-step` compares budget
  allotments, the cash cap, the message line, the deal counter and
  card refills over five single-player scenarios. Both substitution
  rules are covered through the re-deal and Joker in 3.5a. See [Economy pass](docs/memory-map.md#economy-pass).
- [x] **3.8f Alerts, flame and input** — 0x41781c..0x417d32 in
  `alert_pass` and `input_pass`, `source/core/mission_step.cpp`, with
  0x40cf20 in `source/core/fire.cpp` and 0x406000–0x4062e0 shared with
  startup in `MissionInput`. `check-mission-step` compares alarms, team
  reports and the report ring, the flame texture and indices, the
  redraw countdown, mouse, keys and every message poll over five
  scenarios. The [sound comparison](docs/qemu-probe.md#gameplay-with-sound)
  follows 0x417866 into 0x46f640. See
  [Alerts and flame seed](docs/memory-map.md#alerts-and-flame-seed).
- [x] **3.8g Message queue** — 0x417d32..0x418110 in `message_pass`,
  including 0x445930 for empty turns and message types 3 and 4, and the
  local time-out counter 0x90a210. `check-mission-step` compares the
  queue entries, counts, turn and counters. S101–105 cover the local
  time-out post at 0x418089 and mode 1 status posts at 0x417de6.
  Multiplayer remains deferred. See
  [Message queue](docs/memory-map.md#message-queue).
- [x] **3.8h ScrollMap** — 0x41d750 in `scroll_map` and command 5
  (0x4937f0) in `DrawQueue::map`. `check-mission-step` runs seven
  scenarios through 0x418115 and compares arrow keys, edges, radar
  click and drag, Home/End, follow mode, Tab and the queued command.
  See [ScrollMap](docs/memory-map.md#scrollmap).
- [x] **3.8i ReDrawRadar** — 0x418115..0x4181bd in `radar_pass`, with
  0x41e0e0 in `redraw_radar` and the call trace 0x4e7358/0x507488 in
  `MissionLoop::enter`/`leave`. `check-mission-step` runs ten scenarios
  covering follow, influence and plain radars, jamming, idling and the
  unit marks. The SEH fault path (0x41e8c7) is unported. See
  [ReDrawRadar](docs/memory-map.md#redrawradar).
- [x] **3.8j Mission triggers** — 0x4181bd..0x41866f in
  `objective_pass`: trigger types 1–5, effects 4 and 7, the
  announcement, map memory decay and the frame mark. Reinforcement
  orders at 0x424c20 are covered in 3.7a. See
  [Mission triggers](docs/memory-map.md#mission-triggers).
- [x] **3.8k Game speed and updates** — the control flow of
  0x41866f..0x4188e7 is ported in `update_pass` and verified for paused
  frames, countdowns and both update loops. UpDateBuildings (0x457bf0)
  is ported and verified with callback 0x458a10; its other building
  callbacks include production, repair and emplacements in 3.4a, 3.4b and 3.3b. Building destruction
  at 0x42ccc0 is covered by 3.4c. UpDateVehicles (0x451b00) is ported and verified with
  unit callbacks 0x452f10 and 0x457520 and the idle ground path in 3.8n.
  Unit destruction is covered by 3.3d, ore and air transport by 3.1d.
  UpDateEffects (0x45b430,
  `ObjectWorld::update`) is reached from the step and verified with
  delayed objects and effect 4. See 3.8o and 4.1g for the other verified
  callbacks. The drawing passes after the updates (DrawBuildings
  0x41eab0, DrawVehicles 0x426410, DrawEffects 0x42de70, DrawBits
  0x4303f0, SortDrawList, DrawSortedDrawList 0x431040, 0x493840, the
  lights 0x4259d0 and UpDateVisible 0x41ded0) are ported in `draw_pass`
  and verified up to 0x418b2e, where the paused branch joins; 0x4011a0
  and UpDateBuildingPanel 0x41f090 (`panel_pass`, with the queue text
  routine 0x4945a0 and commands 9, 10, 12 and 14) are verified up to
  0x418b78; the local player's placement and the computer-player call
  site, the radar jamming countdown, "Drawing radar stuff..." and the
  pause menu, DrawMessage 0x41fb20, DrawMajorMessage 0x41fd80,
  DrawConsoleMessages, the radar view outline, Update Credits, Draw
  Power, Draw Pointer, the HUD timers, the quit/surrender notices, the
  kill list, mercenary contracts and tech advance
  (`local_player_pass`, 0x418b78..0x41bb12) and the end of the step
  (`finish_step`, 0x41bb12..0x41c81e: building countdown with command
  0xe, the end countdown, SendCurrentPackets 0x401930 with queued
  entries, UpDatePackets, the census and win/lose rules), the radar
  overlay (`radar_overlay`, 0x4191d6..0x4199a7), UpDateComputerPlayers
  0x447d80 up to its AI callees (`update_computer_players`: the per-team
  gate, the call counter, the team rating 0x468740 with 0x468300 and
  0x468600, a computer team's turn and 0x46bec0's own counters, unit
  passes (with 0x46b820 and 0x46c300) and turn switch, the radar mode 2
  return and the turn advance), VehicleOrders 0x423710 (`order_vehicle`;
  command 6 and the direct orders) with message type 6 (0x445b1f), the
  kept order 0x423f70 with message type 7 (0x445b65), the turn routines
  0x4697b0, 0x46ad10 with the attack 0x46a690, 0x46af10 with 0x4687e0, 0x46b260,
  0x46b640, 0x46b6e0, 0x46bd80, 0x4698f0 with BuildingOrders 0x423250
  (command 5, order 0x3e7 and the direct path), 0x469e80, 0x46a5b0, 0x448390, the site
  search 0x448730, the placement tests of 0x421d40 with its command 1
  (the startup placement was already ported), the attack assignment
  0x469020 with 0x468920, the card play 0x44da70 (0x44d960, 0x44d680,
  0x44d440, 0x44d510, cards 11 and 23), FindGoodDest 0x424460, the
  command push 0x444c00, message types 1 and 5 (direct placement through
  0x4224e3, BuildingOrders), and the
  power-up drop 0x41a7d0 with the creation path 0x424d2b of 0x424c20
  (`create_unit_in_step`: the slot reservation and command 2), message
  type 2 (0x445a2a: power-ups as object 27 through 0x429de0, units
  created at once through 0x424c20) with the power-up draw callback
  0x42f150 are verified. See 3.7a for mission-end removal and
  self-destruct. See 3.2 for local actions, 3.4f for the remaining
  building callbacks and 3.6a for the computer base routine at 0x448e00.
  See 4.3f–h for the map and weapon editor and both capture keys. All
  122 step comparisons reach the epilogue, including the paused case.
  DrawSortedDrawList's unit bars and status icons (0x431449), its frame
  redraw (0x4317e3), the corner markers (0x431993, blinking at 0x431d68),
  the unit sprite routine 0x426600 and the tank callback 0x4271a0 are
  verified (S78, S79). See 3.8l and 3.8m for selection and additional
  callbacks. See 4.1c for the full unit draw table.
  See
  [Game speed and updates](docs/memory-map.md#game-speed-and-updates)
  and [UpDateBuildings](docs/memory-map.md#updatebuildings),
  [UpDateVehicles](docs/memory-map.md#updatevehicles),
  [Drawing passes](docs/memory-map.md#drawing-passes).
- [x] **3.8l Selected units and buildings** — 0x430e90, 0x431a44,
  0x431c50 and 0x431e7c in `source/core/mission_step.cpp`.
  `check-mission-step` S80–87 matches labels, ownership, health, clipping
  and redraw. See [selection frames](docs/memory-map.md#selection-frames-and-labels).
- [x] **3.8m Transport and troop drawing** — 0x426f30 and 0x428f70
  in `source/core/unit_draw.cpp`. `check-unit-draw` covers both callbacks
  and `check-mission-step` S86–88 reaches them through 0x416fe0.
  See [unit draws](docs/qemu-probe.md#unit-draw-comparison).
- [x] **3.8n G11 ground and player updates** — 0x457610, 0x456e80,
  0x454d20 and the idle path of 0x45f3a0 in `source/core/unit_update.cpp`
  and `player_controls.cpp`. `check-live-loop` compares the idle turns, input,
  orders, AI rows, checksums and clocks. Movement and combat remain in 3.1–3.3.
- [x] **3.8o Effect motion and timing** — types 0, 1, 12, 13, 14, 30
  and 36 plus the indoor collision path of 35 and 39 in `object_frame.cpp`.
  [1,920 frames](docs/qemu-probe.md#effect-motion-comparison) cover
  object updates, collection, sorting, draws and invalidation.
- [x] **3.8p Power-up pickup** — 0x45da70 in `power_up.cpp`.
  [590 cases](docs/qemu-probe.md#carriers-and-pickups) cover expiration,
  visibility, all 23 rewards, substitutions and the two player indices.
- [x] **3.8 Live loop** — `source/core/mission_runtime.cpp`, 0x4515e9,
  0x40f2d0, 0x41cd90 through 0x41d209. `check-live-loop` matches 1,200
  continuous G11 iterations with exact CRT and both table RNG states,
  complete commands and sampled full records and pixels, including every
  frame of the first 120. See [live comparison](docs/qemu-probe.md#continuous-mission-comparison).

## Phase 4 — Interface and saves (logic in `source/core/`)

- [x] **4.1a Fog animation** — 0x495bb0 called at 0x41d1b7, with the
  image from 0x495ae0, in `source/core/fog.cpp` and `mission_loop.cpp`.
  `check-mission-loop` compares all four phases and every byte of the
  installed FOGGY, SNOWFOG and INDFOG banks at res=0 across eight
  phase sets. `check-panels` adds 96 full-bank comparisons, 64 at res=1.
  These use the controlled mappings described in 2.1n.
  See [Fog animation](docs/memory-map.md#fog-animation).
- [x] **4.1b Indoor battlefield at res=0** — 0x496140, 0x4967e0,
  0x496950, 0x498960, 0x49a130 in `source/core/battlefield.cpp`.
  `check-live-loop` compares the displayed RGB565 pixels including terrain,
  shadows, fog, troops, HUD and cursor. See [display](docs/memory-map.md#live-mission-display).
- [x] **4.1c Unit draw table** — `source/core/unit_draw.cpp` handles all 44
  rows from 0x4c0858, including the no-op and forwarding entries. The
  [draw comparison](docs/qemu-probe.md#unit-draw-comparison) matches
  13,410 calls, including the mortar latch, body and turret offsets,
  alternative sides and both spider origins.
- [x] **4.1d Campaign starts** — `check-campaign-loop` compares G1, B1
  and B7 from selection through 1,200 iterations each with the scheduler and
  renderer used by 3.8. See [coverage](docs/qemu-probe.md#continuous-mission-comparison).
- [x] **4.1e Shaded spans, side colours and new effects** — B3 and
  G7 and B2 through 1,200 iterations in `check-campaign-loop`.
  See [campaign comparisons](docs/qemu-probe.md#continuous-mission-comparison).
- [x] **4.1f Lights and smoke** — 0x495e50, 0x495f00, 0x496040,
  0x49c240 and 0x49ac90. [165 comparisons](docs/qemu-probe.md#particle-and-light-comparison)
  include every particle, both span buffers and the full 640×480 display.
- [x] **4.1g Fragments and fire** — 0x45c380, 0x45c980, 0x45eea0,
  0x42e870 and 0x4301a0 in `object_frame.cpp` and 0x499965 in
  `battlefield.cpp`. [1,440 updates and 74 spans](docs/qemu-probe.md#fragment-and-fire-comparison)
  include both terrain groups and every packed fire colour.
- [x] **4.1h Lasers, shell flashes and lightning** — 0x4956b0, 0x495970,
  0x497880, 0x49bd10 and 0x49bfd0. [151 pixel comparisons](docs/qemu-probe.md#weapon-comparison)
  include gradient clipping and recursive bolts. All 30 campaign starts
  reached iteration 1,200 with the fixed clock and idle input.
- [x] **4.1i Delayed explosion** — 0x45ed70 and 0x42f450 in
  `object_frame.cpp`. The [effect comparison](docs/qemu-probe.md#effect-motion-comparison)
  checks the delay, animation, clipping and redraw with a nonzero origin.
- [x] **4.1j Silo fire, flashes, beam and flags** — effects 16, 17,
  19, 34 and 44, including their draw-time state changes. See 3.3f.
- [x] **4.1k Pickup reveal and animation** — mask 9, the radar, lighting,
  frame clock, pickup and card differences in `reveal_reward`. See 3.8p.
- [x] **4.1l Fades and radial lights** — commands 15, 16, 19 and 20.
  [219 full frames](docs/qemu-probe.md#fades-and-radial-lights) include
  clipped pulses, table overruns and repeated points.
- [x] **4.1m Display dispatch, clipping and palette pairs** — 0x496140,
  0x4967e0, 0x496950 and 0x499c50 in `battlefield.cpp`.
  [406 submissions](docs/qemu-probe.md#display-queue-and-cursor) compare
  1,491 commands, including the unused low-byte selectors.
- [x] **4.1n Light at the last column** — 0x4969ac and 0x496a40
  in `battlefield.cpp`. [Right-edge scrolls](docs/qemu-probe.md#orders-at-the-map-edge)
  check the bank pointer and saved light words past column 127.
- [x] **4.1 Rendering of the battlefield** — terrain, overlays, sprites,
  map animation and clouds in the installed res=0 path. 0x41ea90 is
  a bare return. The cloud positions advance in 0x4259d0. See
  [the dispatch and clocks](docs/memory-map.md#display-command-dispatch)
  and 2.1n for the original reduced-bank fault.
- [x] **4.2a Build bar and footprint** — 0x45f709 and 0x45fcb0.
  `check-player-controls` adds 469 deployment, 404 building and 544
  production inputs, with price, text, quantity, targeting and page changes.
- [x] **4.2b Outgoing messages** — 0x465540 and 0x49da30 in
  `player_controls.cpp`. `check-player-chat` compares 275 cases including
  repeat, the cursor, recipient, orders and the reveal code.
- [x] **4.2c Card panel and cursor** — 0x41f50f, 0x41a225 and
  0x418f58 in `mission_step.cpp`. `check-orders-loop` compares command
  lists, the hand, timers and pixels through pickup, drag and release.
- [x] **4.2d Roster and kill list** — 0x41a9cd. [162 displays](docs/qemu-probe.md#computer-bases-and-team-display)
  compare ranks, team names, contracts and scores across 3,174 commands.
- [x] **4.2e Cursor saves, selection and corners** — 0x49a130,
  0x4981f3 and 0x498500. `check-display-queue` compares 120 cursor
  placements, 40 selection and corner boxes, both shared span buffers
  and every saved pixel. The menu comparisons check the same buffers.
- [x] **4.2 HUD, build bar, card panel, cursors and messages.** See
  4.1m, 4.2a–e and the [local player check](docs/qemu-probe.md#local-player-comparison).
- [x] **4.3a Live mouse and group keys** — `check-orders-loop` runs the
  [G1 input replay](docs/qemu-probe.md#local-player-comparison) from
  briefing to 120 frames through the normal scheduler and renderer.
  It checks raw input through cursor changes, drag selection, group
  assignment, recall, stop, guard, orders and view centring.
- [x] **4.3b Deployment cursor and production drag** — the 580-frame G1
  comparison checks every submitted draw command, ownership and terrain
  after each release, including an occupied footprint.
- [x] **4.3c Message editing and Escape** — `check-orders-loop` adds
  three 120-frame input streams. `check-mission-options` enters the dialog
  through the regular key check and verifies the new time baseline.
- [x] **4.3d Window focus and minimize** — 0x417076 through 0x417214 in
  `mission_step.cpp` and `mission_palette.cpp`. [Nine focus cases](docs/qemu-probe.md#display-recovery)
  cover wait counts, inhibition, palette and XFD rebuilds and the new clock.
- [x] **4.3e Drag cards** — [three campaign replays](docs/qemu-probe.md#battle-card-comparison)
  exercise both factions, an invalid drop, the command queue, summons
  and changes to target ownership through the normal mission scheduler.
- [x] **4.3f Map and weapon editor** — 0x4368a0, 0x438c10, 0x46efc7
  and 0x408440 in `map_editor.cpp`. [227 frames](docs/qemu-probe.md#map-and-weapon-editor)
  cover both banks, macros, terrain, coordinates and all 44 previews.
  `check-mission-step` takes 122 cases through 0x41c818, including a
  second S29 with modified combat rules.
  `check-orders-loop` covers entry, editing and return to G1.
- [x] **4.3g BMP and RAW keys** — 0x41bedf, 0x497250, 0x49a9f0,
  0x4948a0 and 0x494a20 in `screen_capture.cpp`. [Capture comparison](docs/qemu-probe.md#capture-keys)
  includes the following row, stream address and signed name counter.
- [x] **4.3h GIF capture** — 0x46ff80 through 0x470e00 including
  the 0x416f70 callback, dictionary, code width and trailing bytes.
  `check-screen-capture` compares 16 files and key state in 21 cases.
- [x] **4.3i Window procedure** — 0x4052c0, 0x4940d0, 0x493d20
  and 0x495d70 in `mission_runtime.cpp` and `mission_events.cpp`.
  [373 events](docs/qemu-probe.md#sdl-window-events) compare keys,
  coordinates, buttons, focus, activation, queue counts and surfaces.
- [x] **4.3j Mouse and keyboard orders** — `check-window-orders`
  carries nine scripts through the PE message handler and the SDL
  queue. All 1,540 mission frames and 2,945 startup surfaces match.
- [x] **4.3k Group orders at the boundary** — 0x463d49, 0x46409f
  and 0x464221 in `player_controls.cpp`. [154 inputs and five window
  replays](docs/qemu-probe.md#orders-at-the-map-edge) check blocked
  destinations, formation cells, a missing leader and an empty drag.
- [x] **4.3l Indoor weapon selection and empty groups** — 0x41f195,
  0x45f470 and 0x4626d6. [192 inputs and 13 window replays](docs/qemu-probe.md#shots-and-indoor-selection)
  check leftover sort coordinates, writes through the follow index
  and a missing primary or first group member.
- [x] **4.3m Scrolling before a selection** — 0x41f195 and 0x45f562 in
  `player_controls.cpp`. [216 focused cases and five more window
  replays](docs/qemu-probe.md#shots-and-indoor-selection) cover MAPCY,
  effect records, VDEPEND, the allocation table and text.
- [x] **4.3n Empty Shift drag from a building** — 0x460c16, 0x460f10,
  0x462639 and 0x465ec1. `building_controls.cpp`, `mission_step.cpp`
  and `player_controls.cpp` track the [different stack writes](docs/memory-map.md#selection-backups-by-caller).
  `check-building-drag` matches seven window replays. The high word
  of one text pointer depends on the controlled guest stack.
- [x] **4.3o Pinned HQ and lost unit** — 0x418a3a, 0x41df10, 0x41f86d
  and 0x462d27 in `draw_list.cpp`, `mission_step.cpp` and the player
  controls. `check-panel-drag` covers unequal sprite coordinates,
  an empty view and a [single captured member](docs/qemu-probe.md#shift-drag-after-a-selection).
- [x] **4.3p Indoor vent coordinates** — 0x41f195, 0x45f470 and
  0x45f562 in `player_controls.cpp`. [G14](docs/memory-map.md#vent-coordinates-after-an-empty-selection)
  selects index 2188 on an empty Shift drag. `check-indoor-orders`
  checks the owner reads and the writes across two coordinate arrays.
- [x] **4.3 Mouse and keyboard input**, including drag-select and
  deployment, under the controlled [event mapping](docs/memory-map.md#window-events-and-display-lifetime).
- [x] **4.4a Briefing text and crest drawing** — `source/core/briefing.cpp`,
  `source/core/sprite.cpp`. 0x40e87b, 0x40e9e5 and 0x40eac4–0x40ef9a
  with 0x494230 and the black rectangle path at 0x497290. `check-map` compares
  120 RGB565 frames on a controlled background. See `docs/qemu-probe.md`.
  For the timed sequence see 4.4c.
- [x] **4.4b Menu movie selection and updates** — `source/core/menu_movies.cpp`,
  0x47560d–0x4756ec and 0x476b12–0x476d19. `check-ws1` compares four
  concurrent slots, CRT state and pixels for 640 updates across two seeds.
  `window-menu` checks the first 81 SDL dummy surfaces for seed 9.
  See `docs/qemu-probe.md` and 4.4d–e for controls.
- [x] **4.4c Timed G11 briefing** — 0x40e820 in `source/core/briefing_flow.cpp`.
  `check-live-loop` compares each primary unlock, clock and poll count
  through LA, text, crest, LB and loading without a skip.
- [x] **4.4d Load and save dialogs** — `source/core/menu.cpp`, 0x40e1d0,
  0x40e340, 0x4752b0 and the button and edit paths in 0x476200 and
  0x476aa0. `check-menu` compares nine complete dialogs, from graphics and
  movie opens through the last close, the slot and the writer argument.
  See [menu comparison](docs/qemu-probe.md#slot-dialog-comparison).
- [x] **4.4e Front menu, campaign choice and sound controls** —
  `source/core/front_menu.cpp` and `siege.cpp`. The [front menu comparison](docs/qemu-probe.md#front-menu-comparison)
  covers 0x40d910, 0x40d3a0, 0x40d7f0, 0x40dce0 and 0x451790,
  including the route into the load dialog. Multiplayer is deferred.
- [x] **4.4f Opening, main menu handoff and exit credit** —
  `source/core/front_startup.cpp`, 0x4510b5 through 0x4515a7 or 0x451766.
  [Four QEMU comparisons](docs/qemu-probe.md#startup-through-the-main-menu)
  cover the opening bitmap, intro skip, title, menu, two sides, a load
  selection and the exit credit.
- [x] **4.4g In-game options** — 0x41c8ef through 0x41cd09 including
  0x43f7f0, slot selection, restart, quit, sound, speed, palette and
  thumbnail. [Eleven PE runs](docs/qemu-probe.md#in-game-options) check
  the return state. The caller handles mission transitions separately.
- [x] **4.4h Retry, continuation and credits** — 0x4515fb, 0x435580,
  0x41d3f8 and 0x41d49f in `mission_runtime.cpp` and `mission_flow.cpp`.
  `check-mission-clear` covers all 310 marked spans and 0x446450. See
  3.7b for the in-process checks and 5.4d for the application.
- [x] **4.4i Startup before the first menu** — 0x450de0, 0x451026
  and 0x475510 in `front_startup.cpp`, `front_menu.cpp` and `menu.cpp`.
  [Opening comparisons](docs/qemu-probe.md#startup-through-the-main-menu)
  cover the initial wait and terrain palette. `check-launch-loop`
  checks both networks at mission handoff.
- [x] **4.4 Menus, options, briefings, mission flow, credits.** Single
  player with installed data. The multiplayer selection remains deferred.
- [x] **4.5a Building animations in slots** — 0x4324b7, 0x433e17 and
  0x433eee in `save_state.cpp`. [B15](docs/memory-map.md#campaign-state-in-a-live-slot)
  matches the two animation addresses, the 356,547-byte slot and 120
  resumed iterations in `check-save-orders`.
- [x] **4.5b Coordinate count** — 0x402d8e, 0x421740, 0x40faeb and
  0x437e76. Mission startup, the editor and saves share 0x754f74.
  [Live saves](docs/qemu-probe.md#save-and-reload-after-orders) matched
  after G2 and G3 orders.
- [x] **4.5c Switching missions through a save** — 0x43fb1b,
  0x41d399, 0x435639, 0x40f4b2 and 0x40ff65. [G1 to B15 and G2](docs/qemu-probe.md#loading-another-mission-through-options)
  matched through Escape, Load, the five reads and 120 frames.
- [x] **4.5d Save and resume** — 0x43f7f0, 0x4321f0 and 0x451790.
  `check-resume-loop` compares [both sides](docs/qemu-probe.md#saving-and-resuming-in-one-guest)
  through Save, sound settings and Resume. Check slot contents and
  both profile writes using temporary files.
- [x] **4.5 Saves** — `check-save` verifies byte-identical slots, ordered
  state spans, callback repairs and resumed play at 0x4321f0 and 0x433a60.
  `check-slot-startup` verifies all five reads, the first 120 displayed
  frames of a fresh G11 reload and SDL slot loading. See [save and reload](docs/qemu-probe.md#save-and-reload-comparison).
  The slot picker belongs to 4.4.

## Phase 5 — Media, front end and release

- [x] **5.1a Mixer volume ramps** — 0x489d51, 0x489da0 and 0x4882bf in
  `source/core/mixer.cpp`. `check-mixer` compares 649 commands, both
  ramp triples and all 64 channel volumes after each update.
- [x] **5.1b Mixer tables and channel gains** — 0x4886b6 and dispatch
  at 0x488a13 and 0x488d02. `checks/mixer.{s,py,cpp}` compares both
  table sets and 720 channel cases up to the sample mixing call.
  See `docs/memory-map.md` and `docs/qemu-probe.md`.
- [x] **5.1c MMX stereo accumulation and conversion** — 0x4921a0,
  0x488e5a and 0x49271c in `source/core/mixer.cpp`. `check-mixer`
  compares accumulator and PCM bytes for 256 synthetic cases.
- [x] **5.1d Music channel mixing within one tracker tick** — 0x488e8f
  and 0x4888d4. `checks/mixer.{s,py,cpp}` compares 4103 output frames
  and final state for 12 voices in eight MMX stereo modes. See
  `docs/qemu-probe.md`. See 5.1o–q and 5.2i for scalar coverage.
- [x] **5.1e MMX stereo effects pass** — 0x488efa, 0x488b8f and
  0x488fb5 in `source/core/mixer.cpp`. `check-mixer` compares synthetic
  4103-frame effects sequences with and without music across eight modes.
- [x] **5.1f Optional MMX delay** — 0x487116, 0x4928d5 and 0x4925e6.
  `checks/mixer.{s,py,cpp}` compares PCM, delay ring and filter history.
  See `docs/qemu-probe.md`. Normal game use of this callback is unknown.
- [x] **5.1g Installed loose WAV and SMP files** — 0x46f9f0, 0x490196,
  0x48fd07, 0x48ee98 and 0x489fda in `source/core/sample.cpp`.
  `check-samples` compares slots, headers, allocation sizes and padded
  PCM for 102 loads plus three rejections. See `docs/data-formats.md`
  and `docs/qemu-probe.md`.
- [x] **5.1h Stereo MMX effect events** — 0x40d5cb, 0x46f780,
  0x489a5b and 0x486a1f first-attempt setup in `source/core/effects.cpp`.
  `check-samples` matches 22097 stereo frames for the menu click
  and a burst with slot replacement at 44100 Hz. `audio-click` runs
  the standalone SDL preview. See `docs/qemu-probe.md` and
  `docs/memory-map.md`.
- [x] **5.1i Configured waveOut callback without XM** — 0x450eab,
  0x414c94, 0x4864f7 and the no-module path at 0x48848a in
  `source/core/wave_output.cpp` and `mixer.cpp`. `check-samples`
  compares 30 full ring snapshots at three rates in mode 3, including
  tick-zero playback. See `docs/qemu-probe.md` and `docs/memory-map.md`.
  See 5.1r–s for other modes and fallback. Native scheduling remains open.
- [x] **5.1j Mission effects and positional stereo playback** —
  0x41376a, 0x414b2b, 0x416e20, 0x402300 and 0x46f6b0 in
  `source/core/mission_effects.cpp` and `music_playback.cpp`.
  `check-mission-audio` matches the 78 slots and 88 scripted events
  mixed over G1 music. `audio-position` runs the SDL preview. See
  [gameplay with sound](docs/qemu-probe.md#gameplay-with-sound).
  All 15 direct references to 0x9e3bc0 and 0x9e3bc4 are stores.
- [x] **5.1k Type 29 countdown audio** — 0x45b5a0–0x45b732,
  0x416f90 and selector one at 0x489696 in `source/core/objects.cpp`, `music_playback.cpp`
  and `tracker.cpp`. `check-mission-audio` matches seven updates, paired
  channel dispatch and 1024 order requests. `audio-countdown` covers
  the SDL preview. See `docs/memory-map.md` and `docs/qemu-probe.md`.
- [x] **5.1l Type 29 release with no eligible targets** — 0x45b733
  through 0x45bc63 in `source/core/objects.cpp`. The eleven
  additional updates in `check-mission-audio` cover type 11 allocation,
  phase 4 tile changes, release at 71, redraw grids and order 28.
  See `docs/memory-map.md` and `docs/qemu-probe.md`.
- [x] **5.1m Type 29 caller and phase clock** — 0x45b430, 0x42de70,
  0x4189e9, effect dispatch at 0x431102 and 0x42e130 in
  `source/core/object_frame.cpp` and `draw_list.cpp`. `check-object-frames`
  compares 495 scripted frames. `audio-countdown` reaches order 28.
  See `docs/memory-map.md` and `docs/qemu-probe.md`.
- [x] **5.1n Associated type 4 and 11 callbacks** — 0x45c290, 0x45cff0,
  0x42e780 and 0x42ea20. The same frame check covers WinDirect zero
  and the delayed sound path through 0x45b529. See 4.1 for display
  consumption. The optional WinDirect driver path at 0x44e540
  remains outside the supplied configuration.
- [x] **5.1o Scalar accumulation and conversion** — 0x490d90,
  0x4910c2 and 0x491b80 in `source/core/mixer.cpp`. `check-mixer`
  compares 1024 short mixes. See [Scalar mixer](docs/memory-map.md#scalar-mixer).
- [x] **5.1p Scalar music and effects** — 0x488e8f, 0x488efa,
  0x4890fd and 0x4892ec in `source/core/mixer.cpp`. `check-mixer`
  compares 48 blocks across 16 modes. See [Scalar mixer comparison](docs/qemu-probe.md#scalar-mixer-comparison).
- [x] **5.1q Scalar delay** — 0x487116, 0x492020 and 0x4919ef
  in `source/core/mixer.cpp`. `check-mixer` compares another 32 blocks
  including ring words and filter state. See [Scalar mixer](docs/memory-map.md#scalar-mixer).
- [x] **5.1r waveOut format fallback** — 0x486a1f–0x486b49 and
  0x486d6d–0x486ed9 in `source/core/wave_output.cpp` and `effects.cpp`.
  `check-samples` compares 43 scripted query and open cases, including
  errors 12 and 15. See [waveOut format fallback](docs/memory-map.md#waveout-format-fallback).
- [x] **5.1s PCM format and timer integration** — 0x4864f7 and
  0x4895a9 in `source/core/wave_output.cpp`, `music_playback.cpp` and
  `tracker.cpp`. `check-wave-formats` compares 1824 scripted callbacks
  and drives SDL dummy previews. See [waveOut fallback and PCM comparison](docs/qemu-probe.md#waveout-fallback-and-pcm-comparison).
- [x] **5.1 Sound mixer** — the original's mixing of `WAV`/`SMP` at `mixrate`/`mixtype`;
  sample-exact output for a fixed event sequence. `check-samples`
  compares every ring byte for paired Opclick.wav plus OK.SMP at
  three requested rates and eight modes. This covers the waveOut
  mixer before hardware conversion, with scripted device positions.
- [x] **5.2a XM module loading and channel activation** — 0x48ff5e
  memory path, 0x48bdd4, 0x489fda, 0x489648 and 0x4897c1 in
  `source/core/xm.cpp` and `sample.cpp`. `check-xm` matches 49 modules,
  1156 patterns, 1442 instruments, 1422 samples and start/stop state.
  See `docs/data-formats.md` and `docs/qemu-probe.md` for heap conditions.
- [x] **5.2b XM tracker and direct stereo MMX output** — 0x48848a,
  0x48754b, 0x48781b and 0x488062 in `source/core/tracker.cpp`.
  `check-tracker` covers 309322861 frames from all 49 installed modules
  at 44100 Hz, comparing opening rows directly and subsequent blocks
  by checksum. `audio-xm` exercises the SDL preview. See
  `docs/memory-map.md` and `docs/qemu-probe.md` for the BGM10 heap inputs.
- [x] **5.2c Cinematic waveOut playback** — `source/core/music_playback.cpp`
  and `source/core/wave_output.cpp` cover startup at 0x40e62b, 0x46f810,
  0x40e691 and 0x4864f7, then fade and teardown from 0x40e7b3 through
  0x46fbc0. `check-soundtrack` matched 12,158 callbacks across 31
  soundtracks and an irregular replay. See `docs/memory-map.md`.
- [x] **5.2d Main menu music with paired and centered clicks** — 0x451418–0x4514a6,
  0x40d5cb, 0x40dbbd and 0x40dbfb in `source/core/music_playback.cpp`
  and `source/core/effects.cpp`.
  `check-menu-audio` matches 32 callbacks with Stats.xm and four clicks
  from fresh mixer state. `window-menu` drives the SDL stream with the
  background movies. See `docs/qemu-probe.md` and `docs/memory-map.md`.
- [x] **5.2e Title-to-menu audio transition** — 0x4512d6–0x45136c and
  0x4513c3–0x4514b1 in `source/core/music_playback.cpp` and
  `source/sdl3/audio_stream.hpp`. `check-menu-audio` matches 76 callbacks
  across fresh and transitioned entry. `window-title-menu` checks the
  SDL restart. See `docs/memory-map.md` and `docs/qemu-probe.md`.
- [x] **5.2f Campaign music selection and startup** — 0x4513b6,
  0x41361a, 0x414c8b and 0x41cf32 in `source/core/music_playback.cpp`.
  `check-mission-audio` matches all 240 campaign selections and 2760
  callbacks including scripted loading delays. `audio-mission` exercises
  the G5 preview. See `docs/memory-map.md` and `docs/qemu-probe.md`.
- [x] **5.2g Visible campaign audio** — 0x413554–0x414e7d in
  `source/core/music_playback.cpp`, `mission_effects.cpp` and `panels.cpp`.
  `check-mission-audio` compares seven G1 frames with module, sample
  and device state. See [Visible campaign audio comparison](docs/qemu-probe.md#visible-campaign-audio-comparison).
- [x] **5.2h Multiplayer music selection** — 0x41366b–0x4136da in
  `source/core/music_playback.cpp`. `check-mission-audio` compares the
  local track and path for 258 supplied synchronization results and
  terrain combinations. See [Multiplayer music comparison](docs/qemu-probe.md#multiplayer-music-comparison).
- [x] **5.2i Scalar tracker playback** — 0x4895a9, 0x488847 and
  0x488e8f in `source/core/tracker.cpp` and `mixer.cpp`.
  `check-scalar-tracker` compares 309322861 stereo frames across
  all 49 installed modules under the [controlled heap](docs/qemu-probe.md#scalar-mixer-comparison).
- [x] **5.2j DirectSound selection and waveOut fallback** — 0x486b49–0x486ed3
  in `source/core/wave_output.cpp`. `check-samples` compares 14 scripted
  cases including reverse cleanup and mixer error mapping.
  See [device selection](docs/memory-map.md#directsound-selection-and-timer).
- [x] **5.2k DirectSound timer and shutdown** — 0x486294 and 0x486eda
  in `source/core/wave_output.cpp`. `check-samples` compares both buffers,
  cursor alignment, lock recovery and release order with a scripted device.
  See [probe coverage](docs/qemu-probe.md#directsound-comparison).
- [x] **5.2l Running waveOut format changes** — 0x46f5d0 in
  `source/core/wave_output.cpp` and `music_playback.cpp`. See
  [the menu timer comparison](docs/qemu-probe.md#startup-through-the-main-menu).
- [x] **5.2m XM empty instruments** — 0x4877e3 with a fresh guest heap
  in `source/core/xm.cpp`, plus the reused heap in the two tracker tests.
  [BGM10](docs/qemu-probe.md#tracker-comparison) covers both a zero and
  a nonzero adjacent byte. Native Windows heap contents remain unknown.
- [x] **5.2n Movie music** — 0x40e480 with the 0x489747 initial
  level and 0x489d51 ramp. See 5.3g for callback coverage.
- [x] **5.2o Gameplay music and sample triggers** — 0x441ec0, 0x416f90,
  0x421d40 and 0x41781c with the original XM and effects mixer.
  [35 events](docs/qemu-probe.md#gameplay-with-sound) and 71 callbacks.
- [x] **5.2p Gameplay audio from startup** — `check-play-loop` runs
  the G1 and G2 briefing, input, simulation and display with 328
  waveOut callbacks at 0x4864f7. See [the comparison](docs/qemu-probe.md#gameplay-with-sound).
- [x] **5.2q Mission transitions and credits** — 0x41d217, 0x40e480
  and 0x41d49f. [Ten sequences](docs/qemu-probe.md#mission-transition-audio)
  compare 1,593 callbacks and all 191,107,350 bytes of the mixing rings.
- [x] **5.2r Effects across device changes** — 0x4894ee, 0x489e82,
  0x48972a and 0x46fbc0 in `music_playback.cpp` and `wave_output.cpp`.
  [Menu restart](docs/qemu-probe.md#effects-across-an-unload) compares
  56 channel records and 49 callbacks with an active sample. The QEMU
  adapter retains freed bytes. Native allocation reuse is unknown.
- [x] **5.2s Victory audio** — 0x41a747, 0x4864f7 and the active
  clock across 0x41d217. [B10 to B11](docs/qemu-probe.md#sound-from-victory-to-the-next-mission)
  compares every ring byte across 1,087 callbacks, both devices and
  the movie in `check-victory-audio`. A second route matched 1,084.
- [x] **5.2t Samples started on tick zero** — 0x489b01, 0x48833d,
  0x48892d and 0x48898f in `tracker.cpp`, `mixer.cpp` and `wave_output.cpp`.
  `check-early-effect` compares 160 records and 32 callbacks in
  [all four output formats](docs/qemu-probe.md#effects-before-the-first-timer).
- [x] **5.2u Sound during campaign handoffs** — 0x41c71a, 0x41d217
  and 0x4864f7. `check-next-audio` exercises G8, B2, B4 and B12. All 28
  nonfinal pairs matched with sound and again with sound off. These
  checks set the final notice tick. See 5.2s for the earned win.
- [x] **5.2v Continuous audio** — 0x4864f7, 0x40dfa7, 0x40e175
  and 0x46f5d0. `check-boot-audio` and `check-resume-loop` compare
  the [mission timers](docs/qemu-probe.md#one-guest-from-opening-to-mission)
  and the [two reopens](docs/qemu-probe.md#saving-and-resuming-in-one-guest).
- [x] **5.2 XM music** — installed modules and transitions at controlled
  QEMU device positions. The waveOut retry loop is covered by 5.1r.
  Native callback scheduling and unused formats remain outside this check.
- [x] **5.3a Briefing WS1 stream and blocks** — 0x406620, 0x407160,
  0x407230, 0x407460 and 0x407e70 in `source/core/ws1.cpp`. `check-ws1`
  compares ring indices and current frame for LA, CA, LB and CB.
- [x] **5.3b Briefing RGB565 frames** — 0x478d30, 0x407cd0, 0x407a50
  and 0x406b90 via 0x4790e0. `checks/ws1.{s,py,cpp}` compares the full
  brightness table and every pixel on 196 calls including end repeats.
  See `docs/data-formats.md` and `docs/qemu-probe.md`.
- [x] **5.3c Campaign and intro WS1 draws** — `source/core/ws1.cpp`,
  0x40e678, split refill at 0x4071d7, chroma error exits at 0x406c48
  and 0x406ca8. `check-ws1` verifies all 31 clips through the first
  false return, including the early endings of ANIM10C and ANIM12G.
- [x] **5.3d Menu WS1 draws** — 0x478e50 and 0x4790e0, all eight
  Tease clips tested individually across four destinations. The aggregate
  `checks/ws1.{s,py,cpp}` trace covers 15,109 calls across 43 movies.
  See `docs/data-formats.md` and `docs/qemu-probe.md`. Concurrent slot
  selection is covered in 4.4b.
- [x] **5.3e Cinematic timing and skipped draws** — `source/core/cinematic.hpp`
  and `source/core/ws1.cpp`. `check-ws1` exercises 0x40e6ea–0x40e7a9,
  0x479110 and 0x4070a0 with scripted ticks and Escape through the
  original window procedure. `window-cinematic` checks SDL dummy readback.
  See `docs/qemu-probe.md`.
- [x] **5.3f SDL cinematic soundtrack** — `source/sdl3/audio_stream.hpp`
  keeps the timer independent of device consumption. `window-cinematic`
  exercises accelerated playback. All 208 ANIM01C disk audio intervals
  matched original replay at recorded positions. See `docs/qemu-probe.md`.
- [x] **5.3g Synchronized movies and audio** — `check-movie-audio`
  runs the original decoder and mixer together at 0x40e480.
  [33 comparisons](docs/qemu-probe.md#movie-and-soundtrack-comparison)
  match 14,286 flips and 11,965 waveOut callbacks.
- [x] **5.3 Cut-scenes** — all installed WS1 and XM pairs on the
  owner-selected QEMU clock. See 4.4h for the handoff and 5.4b–d for
  SDL presentation. Physical display and device timing remain unknown.
- [x] **5.4a SDL mission display** — `source/sdl3/mission_window.cpp`
  runs the 3.8 and 4.1b path. `window-mission` reads back the full
  sound-enabled G11 startup and 120 consecutive frames with the SDL dummy
  driver. The PE comparison uses the silent configuration in 3.8.
- [x] **5.4b SDL3 application launch** — normal data discovery now runs
  the opening, front menu and selected mission. `window-launch` checks
  Exit, sound settings and both campaign launches through 120 frames. `check-slot-startup` reaches 120 frames of
  a G11 save from the menu. Reached simulation gaps still stop with an address.
- [x] **5.4c In-game dialogs** — `window-launch` enters G1, opens options,
  saves slot 3 with a typed name, switches to 22050 Hz and resumes. It
  reloads the same file and checks 120 more SDL surfaces.
- [x] **5.4d SDL mission transitions** — `window-launch` uses SDL events
  to restart, reload the saved slot, leave and exit. Scripted outcomes at
  the last notice tick exercise defeat, victory and all four final credits
  with audio. [Mission transitions](docs/qemu-probe.md#mission-transitions)
  covers the same branches in the PE.
- [x] **5.4e SDL display recovery** — `window-launch` sends focus,
  minimize and restore events and checks the following 120 surfaces.
  See 4.3d for the original wait and palette operations.
- [x] **5.4f SDL playback** — `audio_stream.hpp` feeds the device
  from the original mixer. [Two device checks](docs/qemu-probe.md#sdl-playback)
  compare 1,593 scripted callbacks and 208 intervals on an SDL device
  thread against 0x4864f7 using the observed byte positions.
- [x] **5.4g Data location and silent launch** — `check-data-path`
  tests `--find-data` and `window-launch` follows the sound-disabled
  branches in an isolated installation. See [launch checks](docs/qemu-probe.md#application-launch).
- [x] **5.4h Opening audio** — 0x4510a8, 0x40e63f, 0x451246,
  0x451284 and 0x45146a in `front_startup.cpp`, `music_playback.cpp`
  and `source/sdl3/front_audio.hpp`. [Seven openings](docs/qemu-probe.md#opening-audio)
  exercise early cancellation, full playback, Exit, both sides and
  three device changes in sound options.
- [x] **5.4i Dialog cursor** — 0x43f83a, 0x493f7e and 0x49a130.
  `mission_options.cpp` retains the [mission cursor](docs/memory-map.md#cursor-at-the-first-options-flip)
  on the first two flips. `check-resume-loop` compares all 40 dialog
  displays before resuming the same mission.
- [x] **5.4j Window events during waits** — `source/sdl3/wait.hpp` keeps
  the original Sleep lengths at 0x40e7db, 0x46fbd1, 0x4514a6 and 0x451570
  and pumps SDL events meanwhile. [Timed launches](docs/qemu-probe.md#application-launch)
  with dummy drivers matched the previous waits within 6 ms.
- [x] **5.4k Resizable window and macOS app** — requested by the owner on
  2026-12-22. `source/sdl3/screen.hpp` scales the unchanged 640×480 frame.
  `window-resize` checks [pixels, bars and mouse](docs/qemu-probe.md#application-launch).
  `scripts/build-app.sh` makes `build/7th Legion.app` with SDL3 inside
  and the 48×48 icon that `scripts/app_icon.py` reads from `legion.exe`.
- [x] **5.4 SDL3 front end** — window, RGB565 surfaces, events and
  playback through SDL dummy drivers. See 4.3i–j and 5.4a–k. Physical
  drivers and native Windows scheduling are outside the reference.
- [x] **5.5a Verification entry points** — `checks/verify.cpp`,
  `checks/verification.inc` and the [headless suite](docs/qemu-probe.md#headless-verification).
  `check-verification-catalog` covered all 101 modes in the 129-test
  build. `check-mutation-catalog` located 1,005 deliberate changes
  across 90 registered tests. It checks their locations and names.
- [x] **5.5b Startup settings and clocks** — 0x494b98, 0x494d67,
  0x450de0 and 0x415586. [Six settings files](docs/qemu-probe.md#campaign-clocks-and-settings)
  exercise the name, defaults, RNG, speed, detail and display fields
  in `check-front-startup` and `check-profile-loop`.
- [x] **5.5c Startup and graphics allocations** — 0x407fb4, 0x408070,
  0x4757c0 and 0x4515ee in `mission_palette.cpp` and `menu.cpp`.
  `check-boot-loop`, `check-boot-audio` and `check-switch-slot`
  compare [allocation order and accounting](docs/memory-map.md#graphics-allocations-through-the-menu)
  from menus into the live mission.
- [x] **5.5 Headless `--verify-diff` suite** covering every gate.
  The [eight release groups](docs/qemu-probe.md#release-groups) hold all
  129 default tests, including the seven milestones in the porting guide.
  On 2026-12-22 a new build directory compiled without warnings and all
  129 passed. The 615-test run with every optional group passed on
  2026-12-19 from the same sources. Seventeen sampled changes across the
  seven milestone groups were detected. The other catalogued changes
  were located and not rerun.
- [deferred] **5.6 Multiplayer** (TCP sockets and DirectPlay) — until the owner decides.

## Owner decisions

Record each answer here with its date.

- 2026-12-19. Use static analysis and the original PE in QEMU. No owner
  Windows session is available. Report host-specific unknowns separately.

- 2026-12-22. The project is named OpenLegion7 and licensed under
  GPL-3.0-or-later. The owner set up the Git repository. Commits and
  pushes need the owner's permission.

The alternate text mode is included in 1.3. The evidence for linked
libraries and function boundaries is in the [executable survey](docs/executable-survey.md).
The QEMU checks use the original routines for their references.

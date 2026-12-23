# OpenLegion7

An open-source engine for *7th Legion* (1997). Requires the original game files.

OpenLegion7 is an unofficial project. It is not affiliated with or endorsed
by the owners of *7th Legion*, whose names and trademarks remain theirs.

A work-in-progress 1:1 portable reimplementation of `legion.exe` 1.00, the 1997
real-time strategy game *7th Legion* (Vision Software), verified against the
original Win32 executable running under bare-metal QEMU. See the
[porting guide](docs/porting-guide.md) for the method.

> **No copyrighted game data is included in this repository.** Supply your
> own installation (for example GOG 2.0.0.5). The installer belongs in
> `workspace/` and the game files directly in `gamedata/`, so that
> `gamedata/legion.exe` exists. Git ignores both:
>
> ```sh
> innoextract -d workspace workspace/setup_7th_legion_2.0.0.5.exe
> mv workspace/app/* gamedata/
> ```

## Status

The SDL3 application runs the opening, both single-player campaigns,
mission menus, save and load, cutscenes, credits and audio with your
installed data. Use the supplied `res=0` setting. The checks exercise
all 48 maps, 30 campaign openings, 43 WS1 clips and 49 XM modules.
See [TASKS.md](TASKS.md) for the verified paths and their limits.
Multiplayer is deferred. A reached unsupported path reports its original address.

## Scripts

| Script | What it does |
|---|---|
| `scripts/pe_info.py FILE` | PE header, sections, imports with address table slots |
| `scripts/pe_resources.py FILE [--list TYPE]` | Resource counts and sizes per type |
| `scripts/fpo_functions.py [FILE] [--csv]` | The 1,166 functions described by `legion.exe`'s FPO debug records |
| `scripts/build-app.sh` | Build `build/7th Legion.app` on macOS |
| `scripts/app_icon.py LEGION_EXE OUTPUT.icns` | Make the app icon from the original executable |
| `scripts/mutate.py --catalog build` | Check that each deliberate change still has one source location and a registered comparison |

Run them with Python 3 from this folder.

## Repository layout

- `source/core/` — portable C++20 library, no SDL or OS UI: data, missions,
  simulation, AI, UI state and draw lists, sound mixing, decoders, saves.
- `source/sdl3/` — SDL3 front end: window, palette presentation, input,
  audio device.
- `checks/` — QEMU differential probes and references.
- `scripts/` — build and helper scripts.
- `docs/` — target identity, evidence per subsystem, open questions.

## Documents

| File | What it is |
|---|---|
| `AGENTS.md` | Engineering and reverse-engineering rules for every session |
| `TASKS.md` | Task ledger in dependency order, with owner decisions |
| `docs/target-manifest.md` | Installer, executable and data identity; imports; formats found so far |
| [Executable survey](docs/executable-survey.md) | FPO boundaries, libraries, timers, data tables, resources and alternate text |
| [Save format](docs/save-format.md) | Slot labels, state spans and compression |
| [Runtime reference](docs/target-manifest.md#runtime-reference) | Original PE in QEMU and limits of driver and heap comparisons |
| `docs/porting-guide.md` | The method, adapted to this executable |
| `docs/porting-lessons.md` | Practices to keep, mistakes to avoid and what is particular to this game |

## Build and check

Run `scripts/build-sdl3.sh` with CMake 3.24+, C++20, SDL3, Python 3.9+,
Clang and qemu-system-i386. Repeat the headless suite with
`ctest --test-dir build --output-on-failure`. The [probe](docs/qemu-probe.md)
runs `build/legion --verify-diff` with a freshly generated reference.
List the executable's comparisons with `build/legion --verify-diff --list`
and the registered tests with `ctest --test-dir build -N`. To compare
one path, for example a group order at the map edge, run
`ctest --test-dir build -R '^check-group-orders$' --output-on-failure`.
See [headless verification](docs/qemu-probe.md#headless-verification)
for the reference formats and how to test a deliberate change.

Build the core alone with `cmake -S . -B build/core -DLEGION_SDL3=OFF`
and `cmake --build build/core`.

For longer [campaign comparisons](docs/qemu-probe.md#extended-campaign-orders)
run `python3 checks/campaign_loop.py --extended build/legion gamedata`.
Append mission IDs such as `G7 B11 B15` to select a subset. Each run
uses the original executable and stops at 4,800 iterations or the
observed ending. Configure with `-DLEGION_EXTENDED_TESTS=ON` to add
the 30 cases to CTest under the `extended` label.

`-DLEGION_LONG_ORDER_TESTS=ON` adds the [order replays](docs/qemu-probe.md#campaign-order-matrix)
under `long-orders` (eight per mission), `sound-orders`,
[`save-orders`](docs/qemu-probe.md#save-and-reload-after-orders) and
[`switch-slots`](docs/qemu-probe.md#loading-another-mission-through-options)
(one each per mission). The same option adds [settings and clocks](docs/qemu-probe.md#campaign-clocks-and-settings)
under `profiles`, [alternate missions](docs/qemu-probe.md#alternate-campaign-and-placement)
under `alternate` and `placement`, and [specific orders](docs/qemu-probe.md#orders-with-varied-settings)
under `profile-orders`. `-DLEGION_TRANSITION_TESTS=ON` adds both sound
settings for every nonfinal mission under `transitions`. Use a separate
[build directory](docs/qemu-probe.md#release-groups) for these tests.
Select one group with `ctest --test-dir build/all -L '^profiles$'`.
The default suite uses labels starting with `gate-`.

## Launch and data location

Run `scripts/build-app.sh` on macOS to make `build/7th Legion.app`. It
contains SDL3 and the icon from your `legion.exe`, but no other game
files, and is signed only for local use. Do not redistribute it. The
window can be resized or made full screen. The picture keeps its 4:3 shape.

Run `build/legion` from any folder, or `build/legion --logo /path/to/app`.
A normal launch (`legion`, `legion APP` or `legion --data APP`) finds the
installation in this order (`source/sdl3/data_path.hpp`):

1. `--data APP`;
2. the `LEGION_DATA` environment variable;
3. the first argument that does not start with `-`;
4. `"gameDataPath"` in `prefs.json` in the config folder
   (`~/Library/Application Support/7thLegion` on macOS, `%APPDATA%\7thLegion`
   on Windows, `$XDG_CONFIG_HOME/7thLegion` or `~/.config/7thLegion` on Linux);
5. `data/`, `gamedata/` or the config folder itself;
6. `./gamedata` and `./gamedata/app`, then the executable's folder and up to
   eight parents, each with `gamedata/`, `gamedata/app` and `data/` (so
   `build/legion` finds this repository's `gamedata/`).

A folder counts when it holds `legion.exe` and `GFX/newfont.bim`, in any
letter case; pointing at its `DATA`, `GFX` or `SFX` folder also works. When
nothing is found, a message box and the system folder picker ask for the
folder and save it to `prefs.json`. `build/legion --find-data [[--data] APP]`
prints the folder a launch would use without asking. The preview and
verify modes below still take APP explicitly.
A normal launch plays the opening movie and enters the 640×480 menu.
Hold Escape for five pictures to skip the intro. Choose a campaign or
load a slot. Escape during play opens the mission options, including
save, load and sound settings. The sound controls and Exit write the installation's
`Siege.ini`. Winning leads to the next briefing or the four campaign credits.
Defeat repeats the current mission. Quit Mission returns to the menu.
Exit shows the final credit. `--logo APP` keeps
the static preview. `ctest --test-dir build -R window-launch` runs the
application with isolated settings and scripted input.

## Briefing text preview

Run `build/legion --briefing G1 gamedata` or substitute G1–G15 or
B1–B15 for the desired mission. The preview shows the completed heading,
mission text and campaign crest over the final LA or CA frame. It uses
the full brightness RGB565 table and skips timed playback. The SDL dummy-driver tests exercise G1
and B5. A native desktop display is still needed to confirm visibility.

## Cinematic preview

Run `build/legion --cinematic intro gamedata` or substitute a campaign
movie stem such as `ANIM01C`. Hold Escape to exit after the first five
decoder steps. The preview uses the 100 ms cinematic clock and skips
presentation when accumulated time exceeds 150 ms. With UseSound=1
and stereo mode 3, the preview plays the matching XM soundtrack using
the configured music level. Clips with no matching module stay silent.
After a soundtracked clip ends or Escape cancels it, the original
fade and cleanup waits take 3.2 seconds. The preview then exits.

## Menu background preview

Run `build/legion --menu-background gamedata`. Press Space to step
the four movies together and Escape to close. The preview plays Stats.xm
with the configured levels. Left-click anywhere to audition the paired
Opclick.wav effect or right-click for the centered version. These are
preview shortcuts. This inspection mode uses
CRT seed 9 to reproduce two simultaneous replacements on update 80.
It stops before the menu controls and logo are drawn. The dummy-driver
test checks the first 81 surfaces, including the replacement clips.

Run `build/legion --title-menu gamedata` to inspect the audio
transition. Press Space at the logo to start the two 1100 ms waits
and the 500 ms menu delay. The title module is loaded but silent.
The menu inherits the mixer clock. The logo and manual advance are
preview controls. Original display timing remains unverified.

## Menu sound preview

Run `build/legion --menu-click gamedata` to play one stereo click.
The preview reads the four audio options in Siege.ini and supports
stereo mode 3. With the installed values it plays at 44100 Hz and
master level 32. It scripts the original timer at 125 ms intervals
and sends half a second of newly mixed audio to SDL. The
briefing preview remains silent.

## Positional effect preview

Run `build/legion --mission-effect 8 44 38 gamedata`. The arguments
are the zero-based slot (0–77), signed X and Y coordinates and the
installation directory. This four-second preview uses G1 with startup
state 3 and issues one event after one second. The camera is at (40, 30)
with its sound center at (50, 37). Try (56, 38) for the other side,
(50, 37) for center or (96, 37) for an out-of-range sound. Setting
musicvol to zero in a separate preview profile isolates the effect.

Run `build/legion --mission-countdown gamedata` to hear the
type 29 countdown request order 34 and trigger slot 33 on channels
6 and 7. The eight-second preview uses G1 with scripted update deltas
76, 1, 80 and 743, then steps by three through the draw callbacks
and the return to order 28. This isolates the countdown from the
rest of the mission simulation.

## Mission window

Run `build/legion --mission G11 gamedata` for the verified indoor start.
It reads Siege.ini, plays the briefing, loads the map and opens the
battlefield at 640×480 with the campaign music. Close the window to quit.
This is an in-progress port. A reached callback without a port reports
its original address.
For the controlled no-input run use `ctest --test-dir build -R 'check-live-loop|window-mission' --output-on-failure`.

Shift+Escape opens the original map editor. F1 toggles its help and X
resumes play. **Use a copy of the installation when editing.** F4, X and
Escape write the six weapon offset files in DATA. The map and macro
save commands can overwrite game files too.

Shift+G writes a numbered BMP or GIF in the game directory.
Ctrl+Shift+S writes a RAW file in DATA on every step while held.
The two shortcuts share the number, starting at zero each launch.
Existing captures with the same names are overwritten.

Use `build/legion --load-slot 7 gamedata` to resume a trusted save
from DATA/SAVE7.SAV. Slot numbers run from 0 through 9. The game writes
and removes DATA/save.tmp during loading. The automated checks use
isolated temporary directories and leave the installation unchanged.

## Campaign music preview

Run `build/legion --mission-music G5 3 gamedata`. Use G1–G15 or
B1–B15 and the unsigned decimal CRT state immediately before the
startup music draw. State 3 gives offset 0. G5 selects BGM18 because
it is indoors. The preview prints the selected filename, starts
with zero elapsed loading time and feeds SDL at scripted 125 ms
intervals. It stops on a tracker order wrap or a reached unknown
operation. G9 with state 3 selects BGM10.

## XM music preview

Run `build/legion --xm Anim/INTRO.XM gamedata` or substitute
`SFX/Title.xm`. This isolated player sends the original MMX music pass
to SDL at 44100 Hz with full master volume. The preview ends after
a block in which the order moves backward or the tracker stops.
It bypasses waveOut scheduling and the effects pass. For empty
instruments the player uses the [fresh guest heap](docs/qemu-probe.md#tracker-comparison)
at 0x4877e3. The contents of a native Windows heap remain unknown.

## Licence

The code in this repository is under the [GNU General Public License](LICENSE),
version 3 or any later version (`GPL-3.0-or-later`). It comes with no
warranty. The licence does not cover the original game, its executable or
its data.

## Where to continue

Every task in the [ledger](TASKS.md) is complete except multiplayer (5.6),
which is deferred. New work starts from a
difference seen during play or a decision on 5.6.

The long pauses after the intro and after choosing a side are
[original waits](docs/qemu-probe.md#application-launch), kept on purpose.

The ledger links each verified path to its original
addresses. All 130 default tests passed with the original startup delay,
terrain palette and network weights. They include [different initial clocks and settings](docs/qemu-probe.md#campaign-clocks-and-settings),
[the alternate campaign](docs/qemu-probe.md#alternate-campaign-and-placement),
[campaign saves](docs/qemu-probe.md#save-and-reload-after-orders) and
[in-game loads](docs/qemu-probe.md#loading-another-mission-through-options)
through the first 120 frames after a load.
The standalone core has no SDL or platform UI imports.

[One guest from the opening to the mission](docs/qemu-probe.md#one-guest-from-opening-to-mission)
exercises both sides with sound off and on. The menu starts the deal
with [two teams](docs/memory-map.md#single-player-setup-before-the-deal)
and uses separate graphics allocations. The [Escape menu check](docs/qemu-probe.md#saving-and-resuming-in-one-guest)
compares the cursor, saved bytes, two device changes and the resumed
game. [B4-message](docs/memory-map.md#terrain-reads-in-varied-campaigns)
also checks a shot that reads the sent message buffer.

Hold J, I, V and E together in the main menu to select the alternate text
and missions. **Alternate G13 can hang during placement.** Six of the
sixteen tested initial position pairs repeat the same search in the
original and the port. Only the [comparison](docs/memory-map.md#alternate-g13-placement-cycle)
stops that search early.

[Opening audio](docs/qemu-probe.md#opening-audio) now compares
the full intro, menu clicks, fades and device changes. The latest
map edge checks cover [burning figures in G13](docs/memory-map.md#burning-figures-at-the-east-edge)
and [vent coordinates in G14](docs/memory-map.md#vent-coordinates-after-an-empty-selection).

[Defeat and retry](docs/qemu-probe.md#defeat-and-retry) follows G1
and B1 from the opening menu through the first 120 frames after
each natural loss. [Map edge checks](docs/qemu-probe.md#orders-at-the-map-edge)
cover group orders, wide vehicles and lighting in the last column.
[Projectile and selection checks](docs/qemu-probe.md#shots-and-indoor-selection)
cover missed shots west of the map, indoor weapon buttons and groups
with missing members and the effect of camera scrolling on selection.
[Two B10 routes](docs/qemu-probe.md#victory-through-player-input)
reach victory at pickup point G and continue into B11 with the original
[effect channels](docs/memory-map.md#effect-channels-across-device-changes).
All 28 nonfinal mission pairs matched both with sound and with sound
off. The [first timer check](docs/qemu-probe.md#effects-before-the-first-timer)
also covers effects triggered before the music clock starts.
[Ten short window replays](docs/qemu-probe.md#shift-drag-after-a-selection)
cover empty selections after a building click, a pinned panel and a
lost group member. The five previously differing order sequences now
match through their final frames. The high word of one selection
depends on the [reference stack address](docs/memory-map.md#selection-backups-by-caller).

| To investigate | Start here |
|---|---|
| Game state and disassembly | [FPO survey](docs/executable-survey.md), [memory map](docs/memory-map.md), [QEMU method](docs/qemu-probe.md) |
| Startup and missions | [Original menu](docs/qemu-probe.md#startup-through-the-main-menu), [continuous mission](docs/qemu-probe.md#continuous-mission-comparison), [campaign replays](docs/qemu-probe.md#extended-campaign-orders) |
| Live orders | [Deployment and production](docs/qemu-probe.md#construction-comparison), [cards](docs/qemu-probe.md#battle-card-comparison), [map editor](docs/qemu-probe.md#map-and-weapon-editor), [AI search](docs/qemu-probe.md#ai-sites-at-the-map-edge) |
| Drawing and input | [Display queues](docs/qemu-probe.md#display-queue-and-cursor), [window messages](docs/qemu-probe.md#sdl-window-events), [display recovery](docs/qemu-probe.md#display-recovery) |
| Persistence | [Slot format](docs/save-format.md), [save and reload](docs/qemu-probe.md#save-and-reload-comparison), [transitions](docs/qemu-probe.md#mission-transitions) |
| Playback | [Gameplay](docs/qemu-probe.md#gameplay-with-sound), [movies](docs/qemu-probe.md#movie-and-soundtrack-comparison), [SDL audio](docs/qemu-probe.md#sdl-playback) |

For a difference during play, record the mission, side, save, input
sequence and `Siege.ini`. Reproduce the first differing frame in a
focused comparison. The [reference environment](docs/target-manifest.md#runtime-reference)
runs the supplied executable in QEMU with controlled imports. Physical
display, OS event delivery, Windows heap contents and device timing on
a particular computer remain unknown. In particular the
[reduced graphics test](docs/qemu-probe.md#reduced-graphics-with-controlled-mappings)
depends on bytes beyond the original allocation.

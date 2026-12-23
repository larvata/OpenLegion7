# Porting guide

How to reimplement `legion.exe` 1.00 so a player can use their own
installation and get the same result from the same mission, settings and
inputs. `docs/porting-lessons.md` lists practices to keep and mistakes to
avoid.

## Establish a reference

Record the executable and data hashes (`docs/target-manifest.md`), the
`Siege.ini` settings (difficulty, speed, `hardness`, detail), the mission and
side, and the input sequence. Label addresses as virtual addresses, RVAs or
file offsets. Keep the installer, game files and raw captures outside the
repository.

For a reported mismatch, capture the last matching state and the first
difference: which unit, which map cell, which field, at which game frame.

## Read the executable

- **Function table first.** `scripts/fpo_functions.py` lists 1,166 functions
  with their exact bounds, locals and parameter sizes, from the FPO debug
  records the developers left in. Use it to seed the disassembler, and to
  check that a recovered prototype has the right parameter size. Code
  without records is mostly the static C runtime and library code (JPEG,
  XM player, sockets).
- **Static libraries.** Identify the C runtime, IJG libjpeg and the XM
  player by their strings and structure and label them; port the game's use
  of them, and replace the libraries themselves with equivalent portable
  code only where the output is proven identical (for example the same
  libjpeg version's decoded pixels, the same mixed samples).
- **Calling conventions** are mostly `__cdecl`; Windows calls are
  `__stdcall`. Confirm from callers.
- **Globals.** `.data` reserves 6.1 MiB, mostly zero-initialised tables:
  map layers, units, buildings, players, sprite banks. Find each table's base,
  stride and count from the code that indexes it.
- **Text data.** Missions and AI scripts are INI and text files: port their
  parsers exactly (comments, whitespace, number bases, missing keys,
  duplicate keys, case).

## Divide responsibilities at the platform boundary

| Location | Responsibility |
|---|---|
| `source/core/` | Data decoding, missions, map, units, orders, pathfinding, combat, battle cards, economy and building, AI scripts, game rules, UI state and draw lists, saves, the software sound mixer's output |
| `source/sdl3/` | Window, palette presentation, input, audio device, cut-scene presentation |
| `checks/`, `scripts/` | Original probes, fixtures, build and comparison |
| `docs/` | Target identity, evidence per subsystem, open questions |

The original draws its own UI into an 8-bit surface and mixes its own
audio, so nearly everything can be ported as computed bytes and samples and
compared exactly. Use byte-backed tables with typed little-endian accessors
for records that routines copy or index directly.

## Translate one observed path

1. Identify the entry point, the decisive instructions and the consumer of
   each change. Decompiler output is a lead; resolve details in disassembly
   and runtime captures.
2. Record field offsets, widths, signedness, globals, list mutations and
   callee arguments in execution order.
3. Capture both branch outcomes and the limits: map edges, the unit cap
   (readme item 6), blocked paths, empty selections.
4. Compare the routine, then repeat the action through the normal input or
   frame path and follow it to completion.

Record for each claim: the executable hash, routine address and instruction
range, fields, fixture and command, observed result and remaining limits,
with **verified**, **inferred** or **unknown**.

### Details to resolve in x86

Operand widths and sign extension; signed versus unsigned branches; division
truncation and arithmetic shifts; x87 use and the control word; the static
CRT's `rand` (its state address and algorithm in this image); every RNG draw
and its order; timer placement (`timeSetEvent` callbacks run on another
thread); list traversal and insertion order.

## Build the differential harness

Run the original in a bare-metal QEMU probe: map `legion.exe` at its image base,
zero the 6.1 MiB `.data` tail, load a real map and mission, stub the Windows
imports a path reaches and trap the rest by name, run routines or whole
frames, and report through port `0xe9`. The static C runtime is inside the
image, so `malloc`, `rand` and the maths functions run as the original's own
code.

Use direct-call probes for routines and frame-sequence probes from a real
mission start, comparing units, buildings, players, map layers, AI state and
the RNG.

## Integration milestones

| Milestone | Original-to-port comparison |
|---|---|
| Assets and first frame | `BIM` sprites, `COL` palettes, `BMP`, map layers; palette indices and pixels of a rendered view |
| Mission start | `Missions.ini` and AI scripts parsed; every unit, building, player and map layer after start-up, for each side and terrain |
| Simulation | Movement and pathfinding, combat, battle cards, building, economy, AI over many frames, with exact RNG state |
| Live loop | 30+ full frames from a real start; then longer runs |
| UI | HUD, build bar, cursors, selection, cards, options; pixels |
| Audio and cut-scenes | Mixed sample output for a fixed event sequence; XM playback; `WS1` frames and their `XM` soundtrack |
| Saves | `save%d.sav` byte-identical; identical state after load |

## Completion and handoff

A path is done when its focused differential check passes, the user-facing
path is exercised, the regression suite passes, the build has no warnings,
and the core builds without SDL. Record the build and headless check
commands in `README.md` once they exist. Keep `TASKS.md` truthful.

One implementation writer at a time; analysis agents write only their
assigned reports. A handoff names the changed files, original addresses,
reproduction steps, checks and results, open branches and the next action.

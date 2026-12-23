# Differential checks with QEMU

## Headless verification

From the repository root, `scripts/build-sdl3.sh` configures a Release
build, compiles with warnings treated as errors and runs CTest. The
original program and its loose files must be in `gamedata`. The
probe reads the executable case-insensitively and checks its SHA-256
before running x86 code. The normal suite needs no Windows session,
physical display or audio device. The window and audio tests use SDL
dummy drivers.

Use `ctest --test-dir build -N` for test names. Select a test with
`ctest --test-dir build -V -R '^check-group-orders$'`. The Python
driver writes the PE result in a temporary directory, passes the
reference path to the same executable used for play, and propagates a
nonzero exit. The comparison reports the first differing frame, field,
pixel or sample where available. Changes to a probe require a new
capture. Keep installed files and raw traces out of the repository.

For buffered runs the PE returns the final guest address via port
0xe9. The driver checks the address and copies the used range from
the RAM file in chunks of at most 1 MiB. For probes that emit the
trace directly, QEMU can write to the reference file. This keeps
multi-gigabyte window traces out of the Python heap. Allow about
6 GiB of temporary space per concurrent victory run for the RAM
file, kernel and comparison input.

`build/legion --verify-diff --list` prints one mode per line. The
dispatcher in `checks/verify.cpp` takes these forms.

| Arguments after `--verify-diff` | Input |
|---|---|
| `rng REFERENCE` or `REFERENCE` | Five runs of 256 little-endian result and state pairs |
| `MODE REFERENCE APP` | Binary output of the corresponding probe and the installation root |
| `ws1 REFERENCE APP STEM` | Video memory and the clip or menu scenario identifier |

The formats are specific to each check. `checks/verification.inc`
lists the comparisons with two file arguments. The dispatcher also
binds the tracker variants and the soundtrack selectors.
`check-verification-catalog` requires unique mode names, a registered
test for every mode, status 2 for invalid arguments and status 1 with
a diagnostic for empty input in every mode. It also tests the old
positional RNG form. `check-tables` exercises the offset
and network table modes as well as the rules. Several drivers run
additional fixtures through a shared mode. A test count and a mode
count therefore measure different things.

### Release groups

Each default test has one label in `checks/gates.cmake`. To run the
default suite in either build, use `ctest --test-dir build -L '^gate-' --no-tests=error --output-on-failure`.
Replace the regular expression with a single label such as `^gate-saves$`
to repeat a group. The seven milestones come from the
[porting guide](porting-guide.md#integration-milestones).

| CTest label | Tests | Evidence |
|---|---:|---|
| gate-assets | 8 | Installed files, map layers, palettes, tiles, sprites, displays and the opening bitmap |
| gate-mission-start | 11 | Tables, settings, both text modes, objects, placement, AI, briefing and mission entry |
| gate-simulation | 34 | Random streams, movement, combat, orders, economy, cards and AI updates |
| gate-live-loop | 20 | Scheduler, both campaigns, player input, outcomes, transitions and SDL launches |
| gate-ui | 21 | Menus, windows, HUD, control groups, editor and captures |
| gate-media | 26 | WS1, samples, tracker, effects, transitions, PCM and SDL playback |
| gate-saves | 5 | Slot bytes, restoration and state after changing missions |
| gate-infrastructure | 5 | Executable identity, data path, core includes, comparison modes and mutation locations |

The 130 tests use 101 comparison modes. `checks/verification.py`
checks the mapping in both directions and rejects a disabled default
test or a group without tests. Negative controls removed `jive-orders`,
disabled `check-launch-loop` and moved every UI test into simulation
in temporary copies. All three were rejected.

To run all 486 extra tests alongside the default suite, use a separate
build directory. Set the parallel count according to available memory
and temporary space.

```sh
cmake -S . -B build/all -DCMAKE_BUILD_TYPE=Release -DLEGION_SDL3=ON \
  -DLEGION_EXTENDED_TESTS=ON -DLEGION_TRANSITION_TESTS=ON -DLEGION_LONG_ORDER_TESTS=ON
cmake --build build/all --parallel
ctest --test-dir build/all --no-tests=error --output-on-failure -j 4
```

### Checking the checks

`python3 scripts/mutate.py --catalog build` verifies all source anchors
and CTest names. To exercise the comparison with a real change, run
`python3 scripts/mutate.py scripts/mutants/group_orders.py shift leader`.
Omit the names to run the entire file. The script copies the source,
checks and build definitions into a temporary directory. Its data path
links to the supplied installation. It first builds and runs the clean
test, then changes one source fragment at a time, rebuilds and repeats
the same test. It restores the file and invalidates affected objects
between trials. A compile error, timeout, inconclusive failure, or a
mutant that passes the comparison makes the command fail. The catalog
check does not run those experiments.

The optional `extended` and `transitions` labels add
[idle runs](#extended-campaign-orders) and [mission handoffs](#effects-before-the-first-timer).
Use `long-orders` and `sound-orders` for [player input with or without
the mixer](#campaign-order-matrix), `save-orders` for [live slots](#save-and-reload-after-orders)
and `switch-slots` for [loading through options](#loading-another-mission-through-options).
The `profiles` and `alternate` labels add all 30 [settings](#campaign-clocks-and-settings)
and [alternate campaign](#alternate-campaign-and-placement) starts.
The `placement` label adds four tests of four G13 roll pairs each.
The `profile-orders` label covers the four longer [varied replays](#orders-with-varied-settings).
For the portable library, configure a second build with
`cmake -S . -B build/core -DLEGION_SDL3=OFF` and run
`cmake --build build/core`. `core-headers` checks that direct includes
stay inside the core or use standard C++ headers. The archive's
undefined symbols can also be inspected with `nm -u build/core/liblegion_core.a`
on hosts with `nm`.

## Bare-metal RNG differential

Run `scripts/build-sdl3.sh` then `ctest --test-dir build -V -R check-rng`.
For another installation run `python3 checks/probe.py build/legion /path/to/app`.
Requires Clang with an i386 ELF assembler and qemu-system-i386 with TCG.

The probe checks the [target hash](target-manifest.md), builds a temporary
multiboot image at 0x100000 and maps PE headers and sections at 0x400000.
The guest scans every byte of [0x4da800, 0xac3b00) for zero. The stack
starts at 0x3ff000. Import stubs start at 0x110000. GetTickCount reads a
controlled dword at 0x180000. Other imports print DLL and name or ordinal
to port 0xe9 and exit. A second boot disables the tick stub to verify the
trap after the first 256 draws.

At 0xade000 the host stages length-prefixed files in the order listed in
checks/probe.py, starting with Missions.ini, GMAPS0.AI and the seven layers
for GMission 1 (Map=0). Each length is a little-endian dword. The RNG smoke
guest only stages these files. The same image builder runs installed
map and mission data in separate [map](#map-and-campaign-probe),
[placement](#setupmission-return) and [loading](#startup-input-comparison)
scenarios. The loading fixture reaches the normal InitGame return with
scripted graphics and sound disabled.

The smoke comparison verifies [srand and rand](memory-map.md). The guest calls rand
256 times from the initial state, then 256 times after each of four ticks
(0, 1, 2, 0xffffffff). The original block at 0x450dee runs through stack
cleanup. A temporary RET at 0x450dfd stops before the next statement.
Each record on 0xe9 contains EAX then the state dword, both little-endian.
The application reads a fresh 10240-byte trace via --verify-diff.
All 1280 pairs matched. A separate build with multiplier 214012 failed
at draw zero with state 2745023 instead of 2745024 despite both returning 41.

## Map and campaign probe

Run `python3 checks/map.py build/legion` or CTest's check-map.
Before the map passes the guest runs 0x450cb0. The fopen adapter for
GameText supplies a memory-backed CRT stream at 0x182000 with flags
0x41, pointing to the installed bytes at 0x183000 after CRLF translation.
The original fscanf, fgetc and row copies run in the guest. Compare all
81920 bytes at 0x85ef60, including unused rows and terminator tails.

The first pass enters 0x402c45 for each installed ID and returns at
0x402e07. The second restores the original MOV at that address, enters
0x402ae0 for G1–15 followed by B1–15 with the same mission number
in 0x8574f8 and on the stack, and runs to the original RET at 0x403346. The CRT state starts at 1 and the cycle at 0.
Both persist across campaign calls. This is a controlled sequence
independent of menu input, saves and Siege.ini.

Four CRT file calls use read-only memory adapters in checks/map.s.
The directory at 0x190000 has 32-byte entries with a terminated name
in 24 bytes followed by size and address. GetCurrentDirectoryA supplies
the C drive root. GetPrivateProfileIntA uses the original section string
to find a pointer at entry offset 24 to six integers for Map, Difficulty,
Terrain, RuinType, RuinX and RuinY. The host extracts installed values
and supplies zero for absent ruin fields. The GetPrivateProfileStringA
adapter checks the key addresses, empty default and size 59. It returns
up to 58 bytes from each installed line with outer spaces and tabs removed.
Windows parsing is unverified.

At 0x402d94 the probe saves registers, emits the raw map and tail-calls
0x438f50 with the original return address. Each pass compares all seven
[map tables](data-formats.md), number, count and final file size both
before and after preparation, then the five working grids. Campaign
records also include the map and difficulty copies before the raw data
and the terrain, variant, cycle, RNG, two coordinate tables, ruin fields
and briefing buffers before the processed data. The first string call
captures the cleared buffers. The return snapshot includes all eight
slots and both object lists, including stale slots. Working grids,
coordinate tables and briefing buffers start filled with 0xa5.

The expanded 103320824-byte trace matched via --verify-diff map. Negative
checks caught MAPL substituted for MAPO at map 0 byte 128, reversed
campaign choice at mission 1, a decode key of 29999 at MAPT byte 0
(32 instead of 63) and a missing RNG draw at map 0 (state 1 instead of
2745024 even with the correct low bit).
Reducing the object limit to 99 failed on map 6, which expected 100.
Skipping Brief1 failed on map 0 at byte zero (0 instead of 67).

## Logo differential and SDL preview

Run `ctest --test-dir build -V -R 'check-assets|window-logo'`.
The asset guest stages LOGO.COL at 0xade000 and LOGO.BIM at 0xade300.
It supplies a 640×480 RGB565 display object at 0x180000 and framebuffer
at 0x200000, then enters 0x47543d with EAX pointing to the COL bytes.
Temporary returns at 0x475488 and 0x476d47 isolate palette conversion
and the menu sprite call. The first frame starts black. Three separate
draws on 0x5a5a backgrounds use (−251, −15), (310, 440) and (5003, 103).
The port matched all 512 palette words and four complete frames. Moving
the menu call down one row failed at word 3908 (0 instead of 19017).

The SDL dummy driver passed a window-surface readback after presentation.
The normal no-argument entry point also stayed in its event loop and
exited cleanly on termination with this driver. A native macOS attempt
reported no displays. The offscreen driver could not initialize OpenGL.
Desktop visibility and input remain unverified.

## Briefing drawing inside check-map

The campaign pass supplies the installed NEWFONT, LEGLOG and CHOLOG
pairs at 0x1a0000, 0x1b0000 and 0x300000. Each BIM follows its 768-byte
COL. The guest runs 0x40e87b–0x40e980 and 0x40e9e5–0x40ea1f and
reports all four packed palettes. It then runs 0x40eac4 through the
heading and all eight lines on a 640×480 RGB565 surface filled with
0x2104. EBX=1 selects the skip-wait path, PeekMessageA returns zero and
the display flip at 0x40ec97 is omitted. 0x494a80 normally returns
immediately. The probe uses it to count draw calls and report frames.

There are four whole-surface comparisons per mission. The first two
follow the first heading and first body characters. The third is at
0x40ee9a after the last line. The guest resumes at 0x40eeae after the
flip and stops at 0x40ef9b for the fourth, after completing the crest
cycle. Each includes the text cursor and crest index. The check also
compares the draw count and restored briefing bytes. It does not test
video backgrounds, allocation, live input, timing, or physical display.

All 120 frames matched. Negative checks failed on GameText row index 7
when the fallback was erased, on map 0 palette word value 1312 instead
of 1280 with combined intensity rounding, and on map 0 crest index 31
instead of 63 with a 32-frame cycle.

## WS1 frame comparison

Run `python3 checks/ws1.py build/legion` for all 43 movies, or append
`gamedata Tease2 ANIM10C` for a focused comparison. For each clip
checks/ws1.s supplies a memory stream for CRT fopen and fread, a zeroed
bump heap for HeapAlloc and RGB565 display fields. It runs 0x478d30
or 0x478e50 and 0x406620, installs the object in slot zero at 0x4c5f08,
and calls 0x4790e0 until false. Normal endings get one extra call.
Menu clips cycle across the four destination quadrants by clip number.
The initial surface contains 0xa5a5 so the untouched area is checked too.

Starting at guest physical 0x4000000 the guest copies the lookup table
and then EAX, current frame, both ring indices and 614400 surface bytes
per call. It stores the end pointer at 0x180034. Shared temporary RAM
avoids sending each pixel through a debug port. QEMU exits through 0xf4.
The harness passes the memory file to
`legion --verify-diff ws1 RAM APP STEM` and discards the image and RAM.
The intro needs about 1.3 GiB of temporary space. This isolates decoding
from presentation, music, input and timing.

Deliberate changes detected by the comparison include value 1 instead
of black scanline pixels on LA call 1 (index 640), a single multiply
and shift for dimming (Tease1 color 3), dropping the second part of a
split read (ANIM01C call 29), and setting the error frame counter one
too low (ANIM10C call 387).

## Concurrent menu movies

Run `python3 checks/ws1.py build/legion gamedata menu-0 menu-9`.
Each case seeds the original CRT at 0x49c530 and enters 0x47560d
with ESI set to 2 as at 0x4755c1. The guest skips the outer register
pops and returns just after the store at 0x4756ec. It calls the four
consecutive update sites from 0x476b12 through 0x476d19 320 times,
returning before menu controls and logo drawing. No other consumers
advance the CRT state between calls.

The probe replaces the 0x478f80 file wrapper with an adapter keyed by
the original filename pointer. Each slot has its own memory stream.
The adapter passes the original sizes to 0x406620 and stores its result
in the slot table at 0x4c5f08. Close at 0x4790b0 leaves the old buffers
in guest RAM until teardown. This check covers successful opens only.

At initialization and after each update the trace compares CRT state,
both index globals, four selected clips and each decoder's frame and
ring cursors. Each update also compares all 307200 RGB565 pixels. A
deliberate change allowing reuse of the outgoing clip failed on seed 9
at update 80 with index 6 where the original selected 2.

## Cinematic loop comparison

Run `python3 checks/ws1.py build/legion gamedata ANIM01C:mixed ANIM01C:outer ANIM01C:inner ANIM10C:late ANIM12G:late`.
The probe enters 0x40e6ea after opening slot zero. It supplies ticks at
0x1b0000 and replaces PeekMessageA, TranslateMessage and DispatchMessageA
with adapters. A requested Escape goes through 0x495160. The original
0x406280 pumps the messages. The 0x494060 adapter counts flips without
swapping surfaces. At 0x40e799 the guest replays the displaced SUB, INC
and MOV, saves the decoder result, residual time, previous tick, clock
reads, pump and flip counts, decoder cursors and full surface, then
resumes at 0x40e7a0. It records exit counters at 0x40e7a9.

The mixed trace crosses the 32-bit tick wrap, includes a backward step
and exercises both 150 and 151 ms. It matches 240 advances and 120 flips.
Holding Escape from the first pump exits after five draws and 11 pumps.
Injecting Escape on the twelfth pump exits inside the wait loop, also
with 12 total clock samples. Both late traces use 200 ms deltas and
match 400 advances with no flips. Deliberately skipping at 150 ms
failed the mixed trace on the first flip. Accepting Escape after four
frames failed the outer trace. This checks call ordering and pixels
under controlled inputs. Desktop scheduling and DirectDraw surface
ownership remain unverified.

## Mixer volume, tables and channel dispatch

Run `python3 checks/mixer.py build/legion`. The guest adapter in
`checks/mixer.s` supplies buffers and fixtures, calls the pinned PE
routines, and streams the observations through 0xe9. The host passes
the fixture and reference to `legion --verify-diff mixer TRACE APP`.
The test compares all 0x24800 bytes produced by 0x4886b6 twice, with
format bytes 0 and 128. Both ramps start at 128 with zero step and
target. The 649 commands include a cinematic fade to zero, a request
equal to current during a fade, invalid levels and full-byte speeds.
After each setter the guest runs 0x4882bf, reporting the return code,
six state bytes and 64 channel volumes. Group fixtures include 256
and 0x80000000 to distinguish byte and signed comparisons.

For 720 synthetic channel records the guest enters 0x488a13 or 0x488d02.
The routine pointer at 0x549340 leads to a register recorder. The guest
returns at 0x488ad3 or 0x488d97 before sample cursor advancement. Compare
the skip decision, AL flags, BL and BH gains, and ECX relative to the
table base. These cases exercise the consumer separately from the ramps.
The following PCM pass uses the same guest after this isolated comparison.

Deliberately letting an equal-level request cancel a fade changed current
from 125 to 126 at command index 2. Dropping ADC carry failed at clipping
byte 3842. Excluding fractional step 181 failed at dispatch case 72.

## Stereo PCM comparison

The same `python3 checks/mixer.py build/legion` command sets 0x549366 to
1 and runs 0x488847 to install the original MMX stereo routines. The
portable implementation uses integer C++20. The first 256 cases compare
every word of a 36-frame accumulator, including untouched guards, and
every converted PCM byte from 0x488e5a. Fixtures cover 8-bit and 16-bit
sources, both destination alignments, channel inversion, interpolation,
saturation and lengths from zero to 33. Removing the initial flags
changed case 28. Dropping the second-lane bias changed case 66.
Omitting the 8-bit sign toggle changed PCM case 20.

The probe restores the displaced POP ESI at 0x488ad3 before entering
0x488e8f. Twelve records share a synthetic 512-byte source. Their
relative sample offsets are relocated to guest addresses. Each of
modes 1, 3, 5, 7, 129, 131, 133 and 135 starts with 5000 frames left
in the tracker tick and requests 4103 frames. Compare 4096 frames plus
the final seven, the remaining tick length and all twelve final sample
indices, phases and active bytes. The last four voices force saturation
before phase cancellation. Reversing traversal failed at PCM byte 1.
Changing the segment length increment from one to two also failed in
the loop test.

## Stereo effects comparison

The same check restores POP ESI at 0x488d97. After the music pass the
guest reloads the 12 initial records, inverts the group selectors and
enters 0x488efa with the music PCM still in the destination. Each of
eight modes runs with music readback on and off and the optional delay
on and off. Compare 4103 frames (2048 + 2048 + 7), the restored tick
remainder and all channel cursors, phases and active bytes. The first
segment is 37 frames and the reload is 113. The callback setup at
0x487116 takes either null or a synthetic six-tap fixture at 44000 Hz.
Starting the ring at 32760 exercises wraparound. Compare every written
ring word, final position and filter history.

Changing the initial tick to 113 failed case 8 at PCM byte 204.
Subtracting 127 on byte readback failed case 16 at byte 1. Omitting
the right channel from feedback failed case 24 at byte 88. Advancing
the ring twice per frame failed the same case at byte 44.

The MMX block comparison excludes tracker updates, installed sound
decoders, the device and real-time audio scheduling.

## Installed sample comparison

Run `python3 checks/samples.py build/legion`. The probe enters
0x46f9f0 with sound active and the loose-file path selected for each
installed WAV and SMP in case-insensitive filename order. The open
adapter supplies a base and cursor for that file. Original file
wrappers 0x489f00 and 0x489f15 reach the PE's memory seek/read routines
0x489f52 and 0x489f80 in place of the CRT calls. Close returns success.
The allocator fills memory with 0xa5 before the game writes it.
The adapter for 0x405060 counts notifications and returns, so the
test can compare all rejected inputs. Native error UI is unverified.

The guest checks the stored slot pointer against EAX, then reports
notification count, pointer presence and the index at 0x4c4628.
For successful loads compare the first 56 record bytes, the actual
allocation size and every padded PCM byte. The executable receives
lowercase filenames, exercising case-insensitive lookup. Removing
unsigned conversion failed at bc.wav byte 0. Allocating 30 extra
samples failed on baseex.wav. Clearing SCRS volume failed on
buildcli.smp at header offset 37.

### Menu click and effect slot replacement

The same check continues through 0x48944d and 0x46f539. It stops
0x46f500 at 0x46f56c to preserve the loaded sample table. The guest
forces MMX, supplies scratch buffers, requests 44000 at 0x4893b0 and
calls 0x486a1f with device 0, mode 3 and latency 250. The waveOut
open, prepare and write adapters return success. The timer adapters
accept the period and return a timer ID without scheduling calls. Tick 1 and a call to 0x4882bf
establish full master levels with no music. The probe selects the
loaded Opclick.wav pointer at 0x4b95f0 and executes 0x40d5cb up to
0x40d601. Compare the accepted format, rate, tick state, channel
steps, pans, levels, flags, masks and groups, then all 18000 stereo
frames from 0x488efa.

For the second pass, issue the pair at ticks 2 through 5 without
rendering between calls. Request OK.SMP at tick 6 through 0x46f780
with default rate, pan and level. It replaces slot zero, the first
of the two oldest voices. Compare eight slots and 4097 more frames.
Changing the second rate to 21000 in a separate build failed on
slot 1.

### Configured waveOut callback

The same sample probe restarts via 0x489623 and 0x48944d with a zero
tick counter. The integer adapter checks the key addresses and supplies
the installed decimal values in read order at 0x450eab. Enter 0x414c94
and stop at 0x414cd7 after setup. Invoke 0x4864f7 ten times with
waveOutGetPosition reporting 22051 + 22050 × i bytes for i from 0
through 9. Dispatch the menu pair after the first callback. Repeat
with levels 21 and 117, mode 3 and requests of 22050 and 11025 Hz.
The last run also dispatches the pair before the first callback.

Compare both cursors, tick remainder, tick length, tick count, first
channel master and every ring byte at each return. Replacing the
unsigned subtraction with a subtraction biased by the ring length
failed at callback zero. Native Windows profile parsing, timer jitter,
failed position queries and hardware output remain unverified.

For the installed options, a manual run of `--menu-click` with
SDL_AUDIO_DRIVER=disk and SDL_AUDIO_DISK_OUTPUT_FILE in a temporary
directory matched all 88200 bytes from the effects cursor intervals
of callbacks two through five, including the wrap. The automated
audio-click test uses the dummy device.

## XM loader comparison

Run `python3 checks/xm.py build/legion`. The guest resets the engine
at 0x48944d, reserves eight effects via 0x489e82 and passes each of
the 49 installed modules to 0x48ff5e with flag 2, selecting the
original memory callbacks. The temporary image contains the modules
in filename order. A zeroed bump allocator at 0x6000000 records
sizes and accepts in-place shrinking. Each load starts with a fresh
heap. The original loader runs through the instrument samples.

Compare the title, order table, timing and channel bytes, every
resized pattern, each 201-byte instrument prefix, 56-byte sample
header and complete PCM allocation. Pointer values are excluded.
The guest calls 0x46f7f0 and 0x46f800 and emits the playing byte and
all 64 pan and mask pairs after each call. This checks channel
selection across the effect boundary. It stops before tracker ticks.

Clearing packed scratch between patterns failed on ANIM02G.XM
(original allocation low byte 245, changed build 65). Omitting delta
accumulation failed at ANIM01C.XM sample byte 1. Keeping the channel
mask enabled on stop also failed on ANIM01C.XM.

## Tracker comparison

Run `python3 checks/xm.py build/legion gamedata --tracker`.
After each original memory load the guest selects stereo MMX mode 3,
44100 Hz, full master levels, eight reserved effects slots and no
active effects. It calls 0x4895a9 and 0x46f7f0. The first two calls
to 0x488e8f request one frame and then the rest of the first row.
Compare those bytes directly. Subsequent calls request 16384 frames.
For each call compare a 32-bit checksum starting at 0x811c9dc5 and
multiplying by 16777619 after XOR with each little-endian stereo
dword. This covers every frame but allows hash collisions.

Check playing state, timing, tick count, position and pattern cursor
at every return. The guest subtracts the pattern base for the current
order. When Bxx changes the order early the verifier uses the guest
pattern allocation stride 0xc120 to account for the still-active
pattern. The first 122 calls also compare channel positions, periods,
steps, sample and instrument selection, command state, gains and
envelope counters. Continue until at least 120 checksum blocks have
run and playback has stopped or an order decrease has been observed.
This samples order changes at block boundaries. It does not exhaust
all possible loops, command combinations or mixer configurations.

For empty instruments the guest exports the byte at +238 before
playback as an input. The bump allocator clears each allocation but
bytes beyond the final allocation can persist from an earlier load.
Unused space between the tables and generated routines is zero in the
probe. See `memory-map.md` for why BGM10 depends on both conditions.

The separate `check-xm` loader check clears the previous arena between
loads and compares all 42 empty-instrument inputs. For playback run
`python3 checks/xm_heap.py build/legion gamedata`. Load BGM10 in
a fresh guest, then repeat with only the last instrument name marked
in a temporary copy. Each compared 11,461,026 stereo frames including
the level reload on channel 0 in block 36. All three changes in
`scripts/mutants/xm_heap.py` were detected.

Subtracting the envelope increment instead of adding it failed on
ANIM01C channel 0 at offset 60 in the first frame. A separate manual
SDL disk run of `--smoke-xm Anim/INTRO.XM` matched the first 5466
frames and the following 16384-frame checksum after excluding one
device buffer of leading silence. Flipping a bit in that block changed
the checksum. The automated audio-xm test uses the dummy device.

## Configured cinematic soundtracks

Run `python3 checks/xm.py build/legion gamedata --soundtrack`.
The guest enters 0x40e62b with sound and loose files enabled, one
matching XM, no effects loaded and the installed musicvol, mixrate
and mixtype. It skips archive filename construction at 0x46f827.
The open adapter returns a base and cursor. CRT seek and read forward
to the original memory callbacks. Return at 0x40e678 before video
setup, resume at 0x40e691, and return at 0x40e6ea before the movie
clock. Timer adapters report success but the harness controls calls
to 0x4864f7. Each movie gets 100 ms per declared WS1 frame. For each
125 ms deadline the guest reports the aligned byte position and hashes
the stereo frames consumed since the preceding deadline, including
the wrap. After the callback compare both write cursors, tick count,
length and remainder, the three ramp bytes, playing flag and entire
ring checksum using the tracker hash above.

At 0x40e7b3 run the original cleanup through 0x40e80d. The Sleep
adapter emits each duration and advances the remaining timer calls
while the device is active. Check the final device, playing, loaded
and channel fields. All 31 movies use the nominal positions. Repeat
ANIM01C with 1024 frames consumed per 24 ms to separate the multimedia
timer from device progress. These 12158 callbacks cover the audio
path separately from the WS1 frame comparisons. Disabling effects
readback in a separate build failed at ANIM01C callback one.

The accelerated SDL test drives the video and audio stream in 100 ms
steps. A real-time ANIM01C run with dummy video and SDL disk audio
initially diverged from nominal timing after 189 intervals. After
separating the clocks, an instrumented build recorded device positions
at the timer calls. Replaying those positions in the original matched
all 208 intervals of SDL output, including fade and stop. The first
positions were 24576, 45056 and 65536 bytes. Disk output stayed in a
temporary directory. The SDL stream request position can differ from
physical speaker position, particularly under resampling. Native
desktop timing and hardware latency have not been compared.

## Menu soundtrack with clicks

Run `ctest --test-dir build -R check-menu-audio --output-on-failure`.
The guest runs 0x451418 through 0x4514a6, swapping the backing file
at 0x451439. Each open resets the memory cursor, including the second
open of Opclick.wav. The guest and port consume 125 ms intervals at
the configured rate, truncating positions to whole stereo frames.
They issue 0x40d5cb after intervals four and five, then the centered
calls at 0x40dbbd and 0x40dbfb after intervals 12 and 16. The probe
sets ESI and EBX to zero for the first branch and reloads the second
sample handle before the second call. These are scripted
events. Button hit testing and native timer jitter remain unverified.

All 32 callbacks matched for the installed levels (64, 64) and a
temporary profile (31, 127). The comparison includes consumed PCM
and full ring checksums, both write positions, tick state, music ramp
and play flag. Removing click dispatch from the port failed on the
fifth ring checksum (1062050943 versus 1682751726 at installed levels).
Forcing the centered call to pan left failed at callback 13 (4067853391
versus 4158328878). The SDL dummy window test drives the stream during
80 movie updates with two paired and two centered events. It checks
surface pixels and stream reads.

A separate temporary build injected left and right mouse presses at
750 and 1500 ms during `--menu-background`, then quit at 3000 ms.
SDL disk output contained continuous music after the initial buffer
delay. With musicvol=0 only two distinct bursts remained. This checks
preview event delivery and device output. Physical latency is unknown.

### Title-to-menu audio transition

The second `check-menu-audio` guest starts with a fresh mixer at
0x4512d6 and ESI equal to one. It substitutes four timer calls for
the duration of the display work and resumes at 0x4513c3. It returns
at 0x451418 to switch the backing file and reset the device position.
The guest keeps the mixer globals intact. Both menu cases now execute
the 500 ms Sleep at 0x4514ab before the first paired click. The
guest observes both title waits and compares device, playback,
loaded and channel fields before and after teardown.

The 32 fresh callbacks and 44 transition callbacks matched at the
installed settings. Temporary profiles with musicvol=31 and soundvol=127
also matched with mixrate set to 44000, 22050 and 11025. Forcing the
remaining tick to zero on close changed the first menu callback from
652 frames left to 750. The normal title delay depends on display
setup. The scripted 500 ms title interval is a test input.

`window-title-menu` uses dummy video and accelerated stream reads.
A temporary build also injected Space after 625 ms into the interactive
preview and quit four seconds later. Separate SDL disk captures had
299008 bytes each, all zero before reopening and nonzero audio after.
The disabled-sound path passed with a temporary UseSound=0 profile.

## Campaign XM startup

Run `ctest --test-dir build -R 'check-mission-audio|audio-mission' --output-on-failure`.
The assembly probe in `checks/xm.s` enters 0x4513b6 with CRT states
3, 1, 6, 4, 9, 2, 0 and 10. These produce offsets 0 through 7 in
order. For each state, the guest exercises 15 mission numbers per
side with terrain words from the installed Missions.ini and player
count one. It stops at 0x4136db to report the original zero-terminated
filename and resolve the matching XM file, then continues the original
load through 0x4136f3. It isolates the successful loose-file path.

The next two calls cover 0x414c8b–0x414cd7 and 0x41cf32–0x41cfb6.
For coverage, the number of scripted callbacks between them equals
the offset. This is a test input. The guest resets the device byte
position and takes eight more callbacks. `checks/soundtrack.cpp`
compares the filename, startup offset, CRT state, both volume triples,
module and device flags, channels, initial order, timer fields, consumed
audio and complete ring checksums. It loads the actual campaign maps
and reuses one startup offset per group of 30. Each fixture begins
with a fresh mixer. The first fixture includes the mission effect
list and visible loading loop. The other 239 isolate music setup.

The 240 filenames include 56 indoor selections and 26 BGM10 selections.
All 2760 startup callbacks matched with the installed options. Removing the
terrain override in a separate build changed G5 at offset zero from
BGM18 to BGM6. Clearing the partial tick at reopen left 159 frames
instead of 318 on the first BGM3 playback callback at offset one.
The SDL dummy audio test runs G5 with state 3 and no elapsed loading
time. The differential run covers only the first second after playback
starts. It does not resolve the later BGM10 heap dependency.

Temporary profiles with musicvol=31, soundvol=127 and configured
rates 44000, 22050 and 11025 also matched all 2760 callbacks. The
disabled-sound CLI path returned without starting the device.

### Mission effect slots and positional playback

Run `ctest --test-dir build -R 'check-mission-audio|audio-position' --output-on-failure`.
For G1 at startup state 3, the guest resumes at 0x4136f3 with
0x4b5658 zero. It runs through the
original list writes, 100-pointer clear, loose-file loads and device
setup at 0x414cd7. The guest resolves each fopen by case-insensitive
name and resets its file position. The check compares all 78 paths,
channel numbers and handle presence, checks guest pointer order
against 0x5b6500, and compares the count of 80 loads including the
two click samples. Repeated filenames keep separate handles.

After eight callbacks, one event per slot enters 0x416e20 at a
scripted source position with camera words (40, 30). Ten more events
use slot 8 at the center, around the stereo and distance boundaries,
and at signed coordinate extremes. Each event compares pan, level,
start tick and one timer interval including the ring checksum.
The 2760 startup and 88 positional callbacks matched the installed
profile and temporary profiles at mixrate 44000, 22050 and 11025
with musicvol 31 and soundvol 127.

Removing the polarity bit changed pan 158 to 30. Reassigning slot 56
from channel 2 to 3 failed the list comparison. Subtracting one more
unit of attenuation changed the first event's level from 50 to 49.
With music muted, SDL disk output from `--mission-effect` at (44, 38)
and (56, 38) favored opposite channels. The left/right dot product
was negative for both. At (50, 37) channel magnitudes matched and
the dot product was positive. At (96, 37) every frame was zero.
Native hardware presentation and event timing remain unverified.

### Countdown audio and XM order changes

The G1 fixture now calls the original type 29 update through 0x4c1ae4
after the positional events. It uses record 3, camera (40, 30) and
fixed-point positions 0x059fffff and 0x04c00000. Deltas 76, 1 and 80
exercise equality, crossing and retriggering. At equality elapsed and
threshold both equal 76. The next call starts both voices at tick 706
at the installed rate. Moving X to 0x0c000000 and clearing the source
entries to -1 exercises inaudible dispatch. The entries become 3 while
both voice ticks stay at 713. The last three calls cover expiration,
the phase 999 exit and the -1 sentinel. Each call compares seven object
fields, two source entries, music request, tracker state, both voice
ticks and a complete audio interval. Eleven further updates bring the total to
2866 callbacks. The object inputs and delays are scripted.

Run `python3 checks/xm.py build/legion gamedata --mission-audio`.
After the sentinel, set phase time to 51 and use owner 2 with a
filtered owner 1 building. Compare all 1040 bytes of the first slot
after each call, including stale fields seeded with 0x55. Clear
0x9d6304 before phase 3 advances to 4. The 2 by 2 rectangle at
(86,48) lies ten cells from (96,38) on both axes. Three tiles
change and one mismatched tile stays intact. At phase 8 compare
times 70 and 71 and both full redraw grids after release. Delaying
release left request 34 at timer 113. Substituting order 27, adding
329 to the tiles or reducing the type 11 width to 115 also failed.

For BGM2 the guest also exercises all 256 order bytes from initial
orders 0, 34, 72 and 255, resetting the row mask and 0x4c7c19 before
each request. The port matches all 1024 statuses and resulting bytes.
Excluding 253 from relative requests returned 16 instead of zero.
Separate broken builds caught an early trigger (elapsed zero instead
of 76), a missing second voice (tick zero instead of 706), request 33
instead of 34 and a cleared source instead of index 3.

`audio-countdown` runs the SDL preview with dummy audio. A separate
SDL disk capture with musicvol=0 contained nonzero audio in 125 ms
intervals 12 through 15, counting from zero. No capture is retained.

## Game table loader

Run `python3 checks/tables.py build/legion gamedata`. The guest
calls 0x402390 after redirecting only 0x49c410 (fopen). Each stream
points at installed bytes in guest memory, with CRLF translation for
text. The image executes its own fread, fscanf, strncmp and fclose.
The string-stream flag prevents a refill from a Windows descriptor.
The original ignores fclose's return value. Every byte of the three
definition tables, 1600-byte tail, 80 binding rows, last index and
three dependency matrices is compared through `--verify-diff tables`.

Two additional installations in temporary directories exercise case
folding at open, missing stuff.dat, prefix matching, repeated sources,
an empty destination and abort on an unknown source. The final case
forces the fifth arithmetic result to change. Removing the fifth store
failed at tail byte 736. Changing the dependency stride to 79 failed
at byte 322. Swapping two unit fields failed at unit 2 byte 22, and
changing the building binding failed at row 20 byte 16.

## Table random generators

The same `python3 checks/tables.py build/legion gamedata` run
compares all 4096 bytes at 0x4afc00 and 2048 bytes starting at
0x4b9e88, including the separate cosine table at 0x4ba288. After
loading the rules, the guest calls 0x40c9e0 with 0x1234ffff and
later with zero. Each seed begins 512 repetitions of this sequence.

| Routine | Argument | Operation |
|---|---|---|
| 0x40ca00 | 0x3555 | Main mask |
| 0x40ca90 | 97 | Effect remainder |
| 0x40ca60 | 0x7fff | Effect mask |
| 0x40ca30 | 61 | Main remainder |

The starting indices 1023 and zero put each routine on opposite
parities across the two runs. Each visits every entry once. The
guest emits both [cursors](memory-map.md#table-random-generators)
and the CRT state after each seed and all 4096 draws, along with
each return value from the four draw routines. This is an isolated
sequence with no mission or profile inputs.

Deliberately wrapping at 512 failed on the main cursor after draw
1025. Replacing the remainder with AND gave 32 instead of 37 on
draw two. Changing the mask to a remainder or incrementing the index
before the lookup failed on draw one. Swapping the two trigonometric
tables failed at sine byte two.

## Active type 29 targets

Run `python3 checks/objects.py build/legion gamedata`. The guest
loads installed rules then calls through the original type table.
Six cases exercise 41 phases with the same 15 building, 15 unit
and 220 effect records supplied to both implementations. Each step
checks the high slot, the two flags, the phase and the CRT state.
Each case ends with a byte comparison of all records. The fixtures
include 500 and 501 pixels, repeated visits in phase seven, the
owner filter, mode one, unit states 501 and 915, low health at
different frame counters and allocation exhaustion. The final
222 calls to 0x429de0 span all 45 types and both slot limits.
This is a controlled simulation fixture, separate from mission startup.

Deliberate changes to the range, half amount, state 915, attacker
width, three-draw loop, reserved capacity and unit cap all failed.
The shortened random loop failed on the very first phase. Changing
the ordinary capacity to 206 returned high index 205 instead of 204.

## Sorted object callbacks

Run `python3 checks/object_frames.py build/legion gamedata`.
The temporary profile has UseSound and WinDirect zero. The guest
uses 0x429de0 for allocation, then 0x45b430, 0x42de70 and, except
on frames 3 modulo 8, 0x4189e9 through the return from 0x431040.
It stops at 0x418af2 before overlay drawing. Scripted delta 900
expires the countdown on frame zero. Subsequent deltas are three.
One delayed object references an inactive unit, another delivers a
sound request and updates unit zero. There are no active buildings.

Across three 165-frame runs the port compares callback state, draw
indices and permutation, display commands including reused bytes,
eight full slots, a unit, the CRT state, channel sources, order and
both grid hashes each frame. The final grids are compared directly.
Without an animation, phase 999 exited on frame 30 and the music
request changed to 28 on frame 41. With a synthetic nonzero address,
both on and off screen, the corresponding frames were 58 and 81.
Freezing the high slot index at loop entry failed on frame 32.
Changing the tie break failed on frame 1. Incorrect frame increment,
delay, flag reset, clipping or high index inclusion failed on frame 0.
`audio-countdown` exercises SDL playback through order 28 using its
own scripted deltas. The object check ends at the command queue.
Desktop presentation and wall time remain unverified.

## Mission offsets and startup networks

Run `ctest --test-dir build -R check-tables --output-on-failure`.
The offsets and networks modes enter through the SDL executable's
`--verify-diff` dispatch. Each invocation of checks/tables.py generates
new guest snapshots. See [table layouts](data-formats.md#mission-offset-tables).

- checks/offsets.s sets the progress suppression flag and enters
  0x40f743 with dirty destinations. RET at 0x40f94f ends the capture.
  File lookup and stat use the installed lengths. Closing the existence
  check leaves the memory stream ready for the original fread. The
  51,460 bytes cover the lookup, all six tables and the last file size.
  A second run uses mixed-case files of lengths one through six.
  Changing the lookup addition from 0x74 to 0x73 in a separate build
  failed at byte 1 with 140 instead of 141.
- checks/networks.s executes the CRT floating conversion setup at
  0x49cb40. Its store at 0x49cb4a installs 0x4a1200 for the indirect
  call at 0x4a0069. Without this setup the uninitialized conversion
  handler reaches GetModuleFileNameA. The guest starts at 0x45106d
  and returns through a stack cleanup at 0x451093. Each fopen gets a
  fresh copy of the stream. The calloc adapter at 0x49deb0 (82 FPO
  bytes, eight argument bytes) advances through zeroed boot memory
  at 0x200000 using both arguments. The original code partitions
  those allocations. The check reconstructs guest addresses from
  portable vector offsets and compares all 426,908 bytes, including
  unused pointer slots, padding dwords and the final exponent table.
  Removing both weight files exercises 0x477c8c. A separate build
  multiplying by 65535 failed at config byte zero with 101 instead
  of 102.

These are loader checks. No live mission, progress graphics, network
evaluation or Windows CRT heap behavior is covered.

## Reset after briefing

Run `ctest --test-dir build -R check-mission-reset --output-on-failure`.
checks/mission_reset.s fills the output regions with 0xa5 and
enters 0x40f504 with progress drawing suppressed. The guest uses
the same file adapters as checks/offsets.s with a fresh stream for
each open. At 0x40fbff it saves the registers and reports the first
snapshot. It restores the original MOV and resumes through 0x40ff3f,
before GetLocalTime. Two passes set word 0x4aebe0 to zero then one.
The effects cursor starts at 1021, wraps to 3 and finishes at 9.
The main cursor advances from 1013 to 10 then 31. The CRT state
stays at one.
The C++ fixture seeds it after constructing CampaignMusic, whose
constructor takes the startup draw. Without that initialization
the first comparison failed with CRT byte 192 instead of 1.

Visible passes run from 0x40f504 through the return at 0x40ff40.
`loading_display.inc` supplies GetCursorPos and the DirectDraw
Lock and Unlock slots. The original performs the RGB565 copy.
Alternate the back addresses 0x200000 and 0x2000000, initially
filled with 0xa55a and 0x1234. At each primary unlock compare
all 307200 words, the counter, adjusted cursor and selected reset,
offset table and grid fields. Six passes begin with redraws 1, 17,
36, 72, 73 and 9. The last inhibits drawing with 0x9e2570 set to
one. Cases 17 and 36 shift the destination by (-2,3) and (1,-2).
A separate no-device run starts at 0xffffffff and checks wrap,
cursor and tick side effects. A stride of 159 groups failed at
redraw 17. Omitting an offset redraw changed the progress count.

The comparison covers all 180 complete unit records and the
[reset fields](memory-map.md#reset-after-briefing). Shortening
the draw loop to five in a separate build failed at 0x8042d0
byte 19 with zero instead of 253. The G1 map and audio fixture
provide storage for ObjectWorld. The guest enters directly after
the briefing, so this check does not establish a complete G1 start.


The first snapshot includes both the lookup and the six offset files,
the fields from 0x40f9c6 onward, all seven random triples, the
6,867 linked records, and both sets of 32-byte rows. Difficulty
7 and 32767 exercise normal arithmetic, word wrap and negative
division with truncation. The old 0x803c40 values are 0 and 2,
and their replacements are 0xffff and 3. Word 0x5474a0 switches
from zero to one to exercise both outcomes for 0x71b5f8. Widening
the byte store at pool +54 to a word in a separate build failed
at row zero byte 55 with zero instead of 165.

The next snapshot checks entire building, unit and 0x6e75c0
records against the previous state plus the writes at 0x40fbff
through 0x40ff3f. It includes five complete grids and the two
55-word arrays and 200 dwords. Replacing the -1 store at unit
+0xd6 with zero failed on unit zero byte 214, expected 255.

## Mission palette

Run `ctest --test-dir build -R check-mission-palette --output-on-failure`.
The guest enters 0x40ff40 with save slot -1, progress suppressed
and log cursor 63. The first snapshot at 0x4100ca includes
GetLocalTime output, the raw COL, allocation bookkeeping and the
[remapped palettes](data-formats.md#terrain-palettes-and-xfd).
Restoring the original CMP resumes through 0x410181. A second
entry at 0x410141 checks reuse. The complete log is compared
after all eight selections, including untouched slot tails.

checks/mission_palette.s provides a fixed SYSTEMTIME, a distinct
GlobalAlloc address per requested size, and mmioOpenA, mmioRead
and mmioClose adapters over installed bytes. The guest executes
its CRT fread and the original allocator's arena decision.
The scenarios cover disabled arena, one byte spare, exact fit,
one byte short, and enough space for all three buffers.
The last case clears the surface pointer and checks the previous
converted tables survive. The four installed terrain indices
include terrain 2 missions 2, 3, 9 and 12 and controls on other
terrains. A second run replaces PAL1.COL in temporary mixed-case
storage with boundary triples.

Changing the strict blue threshold to an inclusive comparison
passed on installed data alone. The synthetic case failed on
variant 1 byte 3 with 11 instead of 12. Selecting XFD 1 for all
terrain 2 cases failed on the filename digit, 49 instead of 51.
The test excludes saved games, drive fallback, compressed files,
non-RGB565 surfaces, progress drawing and actual wall time.

## Terrain banks

Run `ctest --test-dir build -R check-tiles --output-on-failure`.
checks/tiles.s enters 0x40ff40 with the same fresh-start sentinel
as check-mission-palette, a null display object, mission number 3
and an 8 MiB guest arena at 0x2000000. Dword 0x4b5658 is set to
two by the fixture to suppress progress draws while still taking
the tile path. One would skip it at 0x410189. This is an isolated
branch test, without evidence of a native setting of two.

The original loads COL and XFD before each of four terrain
indices at res=0 then res=1. The probe stops at 0x4103b4 or
the first unavailable pair. At 0x408835 an adapter checks EDI
relative to 0x859520 against the loaded length at 0xa133c0.
It executes the displaced instructions for in-file pairs.
For the [TILES2 boundary](data-formats.md#terrain-bim-banks)
it reports the offset and current bytes without reading past
the file. The comparison covers 21,905,376 bytes including the
full allocated banks, troop files, cursor, count, high index,
mode, last size and stop offset. Swapping the row parity in
a separate build failed at terrain zero res=1 bank byte 17561,
expected 195 and got 192.

## Mission panels and icons

Run `ctest --test-dir build -R check-panels --output-on-failure`.
The probe enters 0x40ff40 with slot -1, mission 3 and fresh COL/XFD.
Set 0x4b564c and 0x4b5658 to one to exercise the asset pass while
skipping terrain banks and progress drawing. At res=0 capture AX at 0x416d6a before SEH teardown. At res=1 stop as described below.
For each terrain 0–3 and resolution 0–1, side is the low bit of
terrain XOR resolution. This visits all four icon choices. Compare
the blend flag, final file size, arena cursor, allocation count,
the 32 initial pointers, 25,600 fog pixels and all loaded blocks
including tails. The stream table starts at 0x190000 to keep its
records clear of the scratch FILE at 0x181100. Set 0x753854 equal
to the scripted side and clear the capital pointer and fields before
each case. Compare those fields, the 4096-byte VCLZ history and
109 more pointer slots at res=0 or 85 at res=1.
The heap adapters require one allocation of 25,600 bytes and the
same pointer on release via 0x495ba0 after the snapshot. A fog row
stride of nine tiles instead of ten fails at byte 5153 in the first case.
Reversing the side test fails in block 32 at byte 356 on terrain
zero at resolution zero.

The res=1 probe records EDX after the count read at 0x4084ad
for return addresses 0x4129ea and 0x412a15. Replay the displaced
store and test. At 0x4084d1 for the second return address, capture
EDX if it reaches the 30,522-byte bank limit and exit through
0x408721, returning from the test at 0x412a18. All earlier header
reads replay the original movw and lea. The port must raise
SpriteExtentError with the matching offset and match the already
modified bank. A full run compared 32,064,576 bytes. Starting the
ring at 4077 failed at history byte zero. Sharing the first blue
flag allocation with slot zero failed at the arena cursor.

Repeat the eight cases with 0x4b564c zero. This skips the earlier
banks through the loop at 0x4131a8 and exercises reduced overlays
independently of the GUNANIM boundary. On every route reaching
0x41324e compare all eleven 40-byte filename slots and both word
tables seeded with 0xa5, the reset word seeded with 0xffff, all
eleven pointers, the loaded bytes and AX. The 16 cases yielded
33,896,098 comparison bytes. Changing the slot 2 coordinate from
68 to 72 failed at horizontal byte 4. Skipping overlayx reduction
failed at block 4 byte 54 on the reduced overlay-only route.

## Visible mission loading

Run `ctest --test-dir build -R check-loading --output-on-failure`.
The guest starts at 0x40f504, slot -1, mission 3, one player,
sound disabled and progress enabled. It continues across the
offset loads, record clears and graphics without an intermediate
return. The first case uses terrain 3, side 1, the capital flag
and full asset pass at res=0. The second uses terrain 0, side 0,
no capital and the skipped asset pass at res=1. These are scripted
branch fixtures. At each of 74 primary unlocks per case compare
the counter, arena cursor, allocation count and ten full rows
starting at row 375 for frames 1–69. Capture full frames 70–74,
the log ring seeded
at index 62, sound list, handles, tint, shade tables, allocation
origins and every block. With an 8 MiB arena, terrain 3 allocates
153 blocks totaling 8,676,798 bytes. The door animation takes
the GlobalAlloc branch and the subsequent fan fits in the arena.
Terrain 0 allocates seven blocks totaling 3,146,598 bytes.

Skipping 0x41152e fails at frame 33 on the arena cursor. Changing
the first effect channel fails on 6 versus 5. Dividing by 63
instead of 64 fails at shade 1 byte 1. The fog heap at 0x3a00000
is separate from both arena ranges. An earlier probe placement
inside the panel arena caused a spurious fog byte zero mismatch.

Set 0x507358 to seven teams and snapshot before 0x416907. Compare Sleep(750), five Sleep(16) calls,
79 cursor samples per route, screen fields, the shifted palette,
sparse variables, the complete tile grid and the 8×8 word table.
Script GetTickCount and CRT time(NULL) so the sum wraps. Compare
the stored seed, both final cursors, all 128 shuffled bytes and
both deck dwords after dealing. Run the second route in the same guest to
exercise reuse of the deck. Changing a wait to 17 ms fails on the
Sleep argument. Starting the second band at row 20 fails at grid
byte 5120. Allowing a self-swap fails at deck byte zero (39 versus 7).

Compare all 64 hand words, team defaults, the two reused stack
locals and all 40 bytes at 0x4b0ca0. Re-enter 0x415d3e on side
one at difficulties 2, 3, 6 and 7. Moving the upper threshold to
8 produces band 1 in place of 2 at difficulty 7.

After both uninterrupted routes, install a return at 0x415d3e so
the deal locals survive. Invoke 0x415785 with EAX zero, cursor 63,
three teams and empty hands. Compare the three presets, the side
one mission 2 skip on terrains 0 and 3, a mode override, the
two-player substitution branch and repeated card 5. The last
three deals use controlled deck words to force exclusions and
wraparound. The last case also compares the entire count array
and candidate cursor. Changing the first preset card fails on
0 versus 1. Replacing the candidate count store with zero fails
on 46 versus 1. The isolated two-player case bypasses networking.

The guest first runs 0x450cb0 on a text-mode gametext.txt stream.
Set the two player names to One and Two. Seed team arrays with
0xa5 to expose partial writes. The two complete runs pair map
difficulty and 0x507480 as (8, 1) and (3, 0). Compare all team
rows, names including suffixes, remaining quotas, 0x753440,
0x83a410, the sparse resets, scaled amounts and both cursors.
After 0x4166ce compare the building, unit, effect and editor rows,
stuff tail, editor high index and all three dependency matrices.
The port defers its first rules load until that call.

After both runs install a return at 0x4166c1 and enter 0x415d3e
with two teams, side 1, mode zero and difficulty band input 7.
The table lists the four extra cases. Then stop at 0x415ea3 for
the isolated threshold tests and 0x415d3e for isolated deals.

| Players | Map difficulty | 0x507480 | Initial cursor |
|---|---|---|---|
| 1 | 5 | 1 | 1020 |
| 2 | 6 | 1 | 0 |
| 1 | -7 | -1 | 97 |
| 1 | 32767 | 1 | 200 |

Skipping the overwritten matrix draws fails on cursor low byte
9 versus 249. Scaling by 501 fails at 0x6ccad8 on 72 versus 80.
Clearing a dword at 0x75baa0 fails at byte 2 on 165 versus 0.
Omitting build.dat fails at matrix byte 826 on 1 versus 0.

For the first command update, fill the buffers listed in
`command_spans` in `checks/loading.s` with 0xa5 before each run.
Compare every byte including the untouched tails of the 42-byte
and 44-byte records, the entire 128-turn history and the 12-byte
packet buffer. The two starts exercise 0x4aee00 values 0x1234
and 1. Check the updated log after SetupMission() is appended.
Changing the packet marker fails at 0x9e6400 byte 1 on 127 versus
126. Shifting the 42-byte record clear by one fails at 0x671a20
byte zero. Reducing the 48 history writes to 47 fails at 0xa239f0
byte 1504. Both missed clears expose the original 0xa5 sentinel.

## SetupMission profile comparison

Run `ctest --test-dir build -R check-loading --output-on-failure`.
After each loading snapshot restore the PUSH at 0x416907, resume
the call to SetupMission and run through the radar update at 0x4169fd. A jump at
0x403d6f dumps state before placement. The isolated calls unwind
there. The two loading calls resume the original branch at
0x403d77 and run placement in MMission 3 then GMission 3. Their
earlier graphics inputs remain scripted. The test does not run
an entire campaign mission.

`checks/loading.py` reads installed Missions.ini sections into
a table of signed decimal values. `checks/setup_profile.inc`
matches section and key strings and supplies the caller's default
on missing keys. It supplies the default availability strings
after confirming the installed sections lack both keys. Compare
the generated section, both initial draws, map and difficulty
copies, both 80-word availability arrays, objectives, trigger
arrays, team cash and timers, coordinate tables, selected start,
camera, team count, both table cursors and the CRT state.

The isolated calls start at main cursor 1023, effects cursor 513
and CRT seed 0x12345678. Run G1–15, B1–15 and M1–9 in sequence,
then M1 and M2 with two and three players and M3 and M4 with
mode one. These cover tech and cash selectors 1–3 and the
variant-two override. Use team two, view 20×15, incoming team
count seven and 0xa5 coordinate and timer sentinels. The unused
M slot zero receives 0x13572468 and 0x24681357 in the local
arrays. Seed them relative to a 0x220-byte frame when resuming
through the caller and 0x21c when calling directly. Native stack
residue is unknown.

Dropping building 23 fails on MMission 3. Scaling AI timers by
59 fails on GMission 1 (44 versus 39 in the low byte). Changing
the level-zero base to one fails on GMission 2. Skipping the
six self-pairs fails on the MMission 3 main cursor (47 versus
41). Moving the camera limit by one fails on GMission 5 (112
versus 113). A stale probe jump displacement was corrected and
the references regenerated before these checks.

## Starting vehicles

Run `ctest --test-dir build -R check-startup --output-on-failure`.
This is a partial startup comparison. The guest runs 0x402390,
prepares all seven installed layers through 0x402d94 and calls
0x467d80 and 0x403350, taking a snapshot at 0x4040f8. The port enters
through `legion --verify-diff startup`. The same installed data
supplies both sides, with the original profile API adapters from
the loading check extended for PVStart. Raw guest output is
temporary. The test covers 30 single-player campaign sections
and nine M sections with scripted settings. It does not run
networking or a playable mission. All 30 campaign cases continue
through their AI layouts as described below.

Use main cursor 1019, CRT seed 1, pool difficulty 3, local team
one and 0x803c48 equal to -1. Fill the 180 unit records with
0xa5 before the reset writes at offsets 0, 8, 0x65c and 0xd6.
Start with empty occupancy and type counters. The M cases use
three players on sides 1, 0 and 1. M9 uses variant two with
six teams. M1–4 and M5–8 each run with three, four, five and
six total teams in order. This creates twelve extra bases at
0x403f6d. M9 skips base creation because of the variant.

Compare all 180 units, MAPL, every occupancy byte, team totals,
type totals, serials, creation counters, destination and slot
state, cash, the pool head, first 64 pool nodes, seven team rows,
seven timer words and both consumed random states. The campaigns
produce 153 units. M1–8 add 168 and M9 adds three. After M9
reinitialize the pool and compare eight 0x467bd0 calls individually.
Include invalid teams, a skipped type-6 building, team 92 and
interleaved unit and building links.

`checks/unit_cases.inc` then compares twelve immediate calls with
the same prior state. Check AX after every call, including type
44, the local limit and the case where 177 is the first free
slot. Exercise type 38 translation, a destination inside and
on the edge of a building, signed odd costs, team 92, type 20
and each high-byte flag 1–4. Compare the 500-byte limit message
and timers after the calls.

Using the combined head for both links fails on mixed node one
byte 4 (0 versus 240). Tripling the type 20 value fails on G5
unit zero byte 18 (64 versus 240). Skipping the terrain check
fails on G4 unit zero byte 26 (208 versus 144). Using the
campaign Y offset on M1 fails at byte 30 (208 versus 176).
Including slot 177 changes the last AX from one to zero.

## Campaign AI dispatch

Run `ctest --test-dir build -R 'check-(ai|startup)' --output-on-failure`.
For the parser comparison, enter 0x4040f8 with one player, mode zero,
local team 3, zero balances and 77 in word 0x8349f0. Set building
798 active, type zero at (18,52). Supply the 42 installed Gmaps and
Bmaps files through the fopen adapter. Stop at 0x404912. Intercept
0x421d40 and 0x424c20 to dump each return address, the low words
of type, team, X and Y, eight balances and words 0x4adb30 and
0x8349f0. Return immediately to keep the building array fixed.
Compare ESP+0x54 and the same global state again after fclose.
The guest executes the original sprintf, fscanf, strncmp and sscanf.
The port enters through `legion --verify-diff ai`.

The installed scripts yield 3200 calls. A mixed-case temporary path
adds seven calls including pt_, high type bits, short names, invalid
keys and a duplicate in the last slot. Changing team 92 to 91 fails
on call 868 in Bmaps35. Excluding slot 798 makes the first synthetic
call return to 0x404359 instead of 0x404444.

For all campaigns the startup probe resumes at 0x404116 with
EAX zero and takes a second snapshot at 0x404912. Both creation
callees run normally. Compare 800 building records, MAPT, owner
grids, building serials and counts, the first 300 pool nodes and
flagged unit slots in addition to the vehicle checks above.
Campaign placement adds 224 vehicles and 2238 buildings.
With M sections the totals are 548 vehicles and 2250 buildings.
The test uses decoded installed layers, an identity mapping at
0x77b770, an empty rectangle list and scale one. The later PAStart loop adds three more vehicles on M9.

## Building placement cases

After the reservation checks, `checks/footprints.inc` calls
0x421d40 for all 23 types on both sides at (24,32). Use team
one locally and team two for AI. Alternate scale one and two,
transpose the mapping with the unused nibble set, seed serials
with 32767 and retain pool links. Use alternating 3000 and
3064 terrain, including a rectangle touching the footprint,
a miss and a match at index 199. Repeat the base with 3065
and 2999. Finish with two cap rejections and invalid type 23.
Compare AX, records, MAPT, MAPL, both ownership grids, redraw
and visibility grids, rectangle X, message and timers, balances,
bounds, counts, serials, cycle, pool and team links after each
return. See [Immediate building creation](memory-map.md#immediate-building-creation).

Changing the cap comparison to strict greater-than accepts slot
47. Excluding 3064 changes MAPT byte 5694 in case zero. Using
mask 4 for type 6 changes visibility byte 2718. Zero-extending
the serial changes record byte 22. Replacing the team 99 side
read with zero changes G4 unit 15 byte 4 from 170 to zero.
Moving the initial M base right one cell changes M2 MAPL byte
14413 from 3 to 1.

## SetupMission return

Run `ctest --test-dir build -R 'check-(loading|startup)' --output-on-failure`.
The two probes share `mission_layers.inc` for the installed raw
layers, the original calls at 0x402d94 and 0x402d99, the grid
reset through 0x402e06 and 0x46e1f0. They share the profile
adapters and team comparisons. The isolated startup cases use
view 20×15. The M cases cycle cash selectors 0–3 and difficulty
selectors 0–2. Snapshot the last placement pair and campaign bt_
count, then resume at 0x404919 after replaying the displaced
instruction. After RET, compare units, occupancy, team state,
cash, RNGs, difficulty, tech, availability, coordinate lists and
the three final dwords. MAPT and the buildings are compared just
before PAStart. Its unit creator has no writes to either. The 39
sections finish with 551 active units and 2250 buildings.

The loading routes use maps 52 and 14, alternating lobby side
words in M3 and campaign initialization in G3. Pass the terrain
scale from the loaded tiles. Keep mission state across both calls.
Recreating it at the transition loses the cycle at 0x4b5b78 and
changes G3 building zero byte 48 from five to zero. Compare the
seven layers, every unit and building, team rows, redraw and
visibility grids and the first 300 pool nodes after placement.
These routes still use scripted earlier graphics settings and
sound disabled.

Removing the 2000 deduction changes G1 balance byte zero from
152 to 216. Raising the multiplayer floor by one fails on M5.
Adding one pixel to the X position changes M9 unit 90 byte 26
from 16 to 17. Changing initial base type to one fails on M3
building zero byte four. In a temporary copy of Missions.ini,
replace the first PAStart value in G1 with 210100000000001.
The total increases to 556. Omitting the repetition index from
the X step changes G1 unit six byte 26 from 208 to 112.

## Startup radar comparison

The two loading routes now continue from 0x416910 to 0x4169fe,
checking the 64 log slots and cursor, terrain variant, color grid,
object grid and 0x668cce. The 39 standalone sections run the
same caller after the SetupMission snapshot with the installed
Terrain values, cycling 0x5474a0 through 0–3 and seeding 0x66cd60
with seven. Start the visibility destination with 0xa5 bytes
and the source with repeated 0x11223344 dwords. Only M9 copies
the source. These are indexed radar buffers before presentation.
See [Startup radar](memory-map.md#startup-radar).

Moving the initial word by two bytes changes G4 color zero
from 203 to 201. Using the positive edge color for both directions
changes G1 byte 1324 from 132 to 44. Always copying MAPO changes
G1 object byte 10324 from zero to four. Omitting the variant-two
copy changes M9 byte zero from 68 to 165. Shortening the log
string to DrawRadar() fails on M3 log slot eight byte nine.

## Startup input comparison

Run `ctest --test-dir build -R check-loading --output-on-failure`.
After the radar snapshot, checks/startup_input.inc replays the
displaced MOV and resumes at 0x416a03 with a stack frame for
the normal return at 0x416d81. M3 enables the two display flips
and coordinate writeback. G3 skips the flips and uses origin
(27, -23). Both keep sound disabled and save slot -1.

The PeekMessageA adapter updates raw coordinates and buttons
then reports an empty queue. The first seven polls keep
0x507364 set. Compare the 6662 polls, all 3072 history words
per route, final input state, display waits and pixels, dirty
array clears, time, log, flags and AX. Reducing the left read
from six polls to five changes M3 poll count byte one from
26 to 25. Dividing by four instead of three changes the low byte
of 0x8046e8 from 130 to 226. The fixture does not exercise window dispatch or SDL
input delivery. See [Startup input and return](memory-map.md#startup-input-and-return).

## Visible campaign audio comparison

Run `ctest --test-dir build -R check-mission-audio --output-on-failure`.
The first G1 fixture starts at 0x413554 with progress 65, one
prior log entry and two scripted back surfaces. Initialize the
channel tables with 0x493b60 using the installed PAL3.COL and
the existing PAL3.XFD buffer. Stop for filename resolution at
0x4136db, switch the file adapter from module to samples at
0x4136f3, then continue through 0x414e7d. Compare every RGB565
pixel at each primary unlock, along with progress, sample count,
log cursor, loaded word and the two bytes at 0x54931b. Compare
three 256-byte log writes, tint and all 65 shade rows after the
last flip. The following waveOut callbacks use scripted timing.
The earlier graphics pass and live OS scheduling are outside this
fixture.

Moving both click loads before frame 69 changes the sample count
from 78 to 80. Opening the device before frame 70 changes the
active byte from zero to one. Both mutations fail the comparison.
See [Visible campaign audio](memory-map.md#visible-campaign-audio).

## Multiplayer music comparison

After the last campaign callback, `check-mission-audio` enters
0x41366b with player count two. Supply -1 and 0 through 127 at
EBP-0x20, first on terrain 0 and then terrain 3. Stop before
the module load at 0x4136db. Compare the resulting local dword
and full NUL-terminated path for each of the 258 calls. Using
remainder by 15 in place of AND 15 fails for -1 on terrain 0.
This tests selection after synchronization. No network transport
runs in the fixture. See [Multiplayer music selection](memory-map.md#multiplayer-music-selection).

## Scalar mixer comparison

Run `ctest --test-dir build -R 'check-(mixer|scalar-tracker)' --output-on-failure`.
In checks/mixer.s the first 40 blocks still use MMX. Cases 40–119
clear 0x549366 and repeat five groups of 16 modes. The low three
bits select channel count, PCM width and interpolation. Bit 7
selects the clipping table fill. Generate the tables at 0x4886b6
and install the routines at 0x488847. Each case renders 4103
frames from the same twelve voices and checks every output byte,
remaining tick, cursors, phase and activation.

| Cases | Passes |
| --- | --- |
| 40–55 | Music |
| 56–71 | Effects alone |
| 72–87 | Effects over music |
| 88–103 | Effects alone with delay |
| 104–119 | Effects over music with delay |

The delay cases use 44000 Hz, cutoff 8250, feedback 71 percent
and the MMX fixture's six taps. Compare the history dword, ring
position and every written ring word across wraparound.
checks/scalar_mixer.inc then repeats 256 short calls for each of
four mono/stereo and byte/word combinations. Compare all 72
accumulator dwords including untouched lanes, then the output of
0x488e5a. In stereo case 16 fill row -5 with 0x12345 and supply
the gain pair observed in BGM11. This distinguishes two reads
that both return zero under the tracker's normal memory layout.

Using the left gain alone changes case 40 byte zero from 93 to
36. Shifting by eight changes case 42 byte zero from 252 to 248.
Using the new gain on the old filter value changes case 88 byte
45 from 105 to 104. Treating the left byte as unsigned selects
a row outside the supplied memory in stereo case 16.

`python3 checks/xm.py build/legion gamedata --scalar-tracker`
uses the [tracker comparison](#tracker-comparison) with the MMX
flag cleared before 0x4895a9. It exports 128 KiB before the gain
table as input. All 49 modules matched across 309322861 stereo
frames, with direct PCM for the first row and checksums thereafter.
Forcing MMX in the port changes ANIM01C block zero byte zero
from 152 to 150. This exercise uses the controlled guest heap.
The native waveOut device and timer are outside the comparison.
See [Scalar mixer](memory-map.md#scalar-mixer).

## waveOut fallback and PCM comparison

Run `ctest --test-dir build -R 'check-(samples|wave-formats)' --output-on-failure`.
After the first 30 timer callbacks, checks/wave_formats.inc
replaces waveOutOpen with an adapter that exports the flags and
18-byte descriptor on each call. Compare the original return
code, mixer rate and mode, then for successful opens the committed
descriptor, both initial cursors, ring length and every silence byte.

The 43 cases include zero through twelve rejected queries at
44000 Hz, all eight mode values at 44000, 22050 and 11025,
the last mono option and exhaustion at 11025, an actual open
failure, both sides of the 33075 threshold and a request of 4000.
For 40 successful opens, let S be the byte rate divided by eight,
rounded down. Report positions 1+S, 1+2S and 1+9S. After the
first callback issue the paired Opclick.wav at 0x40d5cb and
OK.SMP with default sample parameters at 0x46f780. Compare
the entire ring, both cursors, tick count, tick length, tick
remainder and channel master at each return. These checks are
byte comparisons before any SDL device conversion.

Stopping on a rejected sample rate of 11025 instead of the
byte rate loses the next query in case 4. Changing byte silence
to zero changes the initial ring at byte zero. Forcing alignment
to four changes the first effects cursor in that case from
49460 to 49456. Changing the 8-bit candidate to nine fails at
the descriptor.

checks/wave_formats.py creates temporary profiles for the same
24 combinations, leaving the installed files unchanged. Each
runs the fresh menu and title transition comparison for 76
callbacks and the SDL dummy click preview. At strides one and
two, the guest and port hash each byte with the same XOR and
multiply used for stereo dwords. This includes the final byte
of an odd-length mono ring. The four-byte case keeps the
original dword hash. A separate dummy title-to-menu smoke run
passed for all 24 profiles. See [waveOut format fallback](memory-map.md#waveout-format-fallback).

## DirectSound comparison

Run `ctest --test-dir build -R '^check-samples$' --output-on-failure`.
The samples probe includes `checks/direct_audio.inc` and runs the
original setup routine with scripted device vtables. The application
compares the operation order and results with `checks/direct_audio.hpp`.
Cases 0–7 cover a missing factory, failed creation, priority failure,
emulation and failures creating or formatting buffers or starting playback.
Cases 8–13 cover stereo and mono success, zero and 65 channels, failure
opening waveOut after mixer rejection, and a rejected first format.

For each successful DirectSound case compare five callbacks and shutdown.
Seed the 32768-byte scratch and device buffers with 0x5a and 0x77.
For callback t starting at zero, use play = (29003 + 6500*t) mod 32768
and write = (play + 1503) mod 32768. Exercise nested entry, the click
sample, a recovered lost lock, generic failure, two consecutive losses
and final success. Compare both buffers after each call. No XM module
is active. These calls do not measure native scheduling or SDL playback.

Deliberately changing the emulation bit failed case 3. Disabling lost
buffer recovery failed case 8. Using the write cursor for music produced
30504 instead of 29000 in case 8. Propagating the inner mixer result
returned 7 instead of 5 in case 12.

## Mission loop and fog comparison

Run `ctest --test-dir build -R '^check-mission-loop$' --output-on-failure`,
or `python3 checks/mission_loop.py build/legion /path/to/app` for another
installation. `checks/mission_loop.py` stages the installed FOGGY.BIM,
SNOWFOG.BIM and INDFOG.BIM (16740 bytes each) at 0x1b0000, 0x1b5000 and
0x1ba000, and places RET at 0x41d211 and 0x41d217 so each call to
0x41d0a7 returns after one iteration. `checks/mission_loop.s` replaces
timeGetTime, PeekMessageA, TranslateMessage and DispatchMessageA through
their IAT slots, and patches 0x416fe0 with a callback that reports its
argument and the frame headers. A patch at 0x41c860 reports state, then
runs the displaced prologue and continues in the original at 0x41c866. The surface pointer
0x4d7de0 is zero, so the DirectDraw lock at 0x492c7f is not reached.

Before each of eight scenarios the guest copies bank `id mod 3` to
0x1d0000, stores that address at 0x763370 and calls the original
0x495ae0. Its malloc at 0x49d370 is patched to return 0x1e0000, so
the image is at a controlled address. The four fog phases are then
id × 0x1ff000, id × 0x3f0000, id × 0x3fe000 and id × 0x210000 at
0xa57564, 0xa57568, 0xa57558 and 0xa5755c. These exceed 23 bits from
scenario 1 on, carry fractions into the integer part and differ
between views. The original 0x495bb0 runs unpatched. The 0x41c860
patch reports the frame headers, the four phases and all 16740
bank bytes, including headers, and preserves ESI.

Scenarios 1, 2 and 5 also request options: blocked by word 0x716632
in 1, and with two and three players in 2 and 5, toggling pause 5 to
-4 and 0 to 1. After each iteration the guest reports pause, 0x4af818,
0x71b3e2 and both history slots written by 0x41c860 and 0x41d1ce.

The application loads the same installed bank, builds the image with
`build_fog` and runs `advance_mission`, which calls `FogScroll::animate`
at the same point. All eight traces matched. Temporary builds failed
as follows: rounding the blend up at bank byte 147; reading the second
view untransposed at byte 144; dropping the fractional carry at fog x;
replacing the AND 127 wrap at loop 1 byte 3255; omitting the four
header bytes at byte 136; transposing the builder's tile choice at
byte 1170; animating after 0x41c860 at fog x; and adding the whole
elapsed time to baseline at the loop 1 step baseline. For 0x41c860,
omitting the baseline reset, also resetting it after a pause toggle,
using a boolean toggle, skipping the key record, keeping 0x4af818 and
keeping the request each failed.

## Simulation step prefix comparison

Run `ctest --test-dir build -R '^check-mission-step$' --output-on-failure`.
`checks/mission_step.s` now calls 0x416fe0 for 122 cases and
reports at the epilogue 0x41c818. The port calls `run_step`.
The earlier stops and mutations below document how the coverage
grew from the first eighteen scenarios. The stops were removed
as each callee was implemented. The 122nd case repeats S29 immediately
with unit 19's weight at 0x4c0e16 zero and class at 0x4c0e12 set to 31.
Both are restored to the installed 60 and 18 before S30. Replacing
these reads with constants changes pool node 6802 byte 20 from 24
to 240 or 0. S46 gives the state-6 unit a nonzero threat at x=640.
Admitting it at 0x46bf2a changes the first byte at 0x666620 to 128.
See the [final entry and return
comparison](#map-and-weapon-editor). Python stages GameText rows
0–5, 34, 36, 37, 39–41, 205–210 and 278 at 0x85ef60 and team names
at 0x78b770. PeekMessageA reports each call and returns zero. timeGetTime,
Sleep and GetCursorPos are replaced through their IAT slots; the cursor
is (100 + scenario, 200 + scenario) with adjustments 3 and -2.

Each scenario fills 0xa54c00, 0xa539f0, the whole 0xa239f0 block,
0xa55e00, 0xa56010 and the history ring with distinct bytes and sets
the scalar outputs to nine. Scenario 0 is single player with frame
time 4 over six effect delays (10, 0, 3, -5, 0x7fffffff, 4) and two
beyond the count. Scenario 1 uses frame time 0x1fffe (low word -2)
and a minimized window that the third Sleep restores. Scenario 2 has
a busy cursor poll, 0x4afbe8 at 0x80000000, a count of -1, frame word
65 and frame slot 127. Scenario 3 starts inactive, has no effects,
local player 2 and mismatching checksums. Scenario 4 runs frame 96, so
0x401de3 stores the state CRC, with a unit, a building, 0x9e2550 and
0x9d5a70 set. The application compares every reported field, all four
tables, the whole ring, 0x4b6530/34 and each tick and Sleep argument.

Every scenario sets cash, tech, kills and allotted totals per team row,
fills the sprintf buffer 0x4dc128 with 0x5a and empties the hands.
Scenarios 0 and 1 stay below 0x8046f0, scenario 1 with negative frame
time. Scenario 2 pays all rows under tech level 1, two rows at the
50000 cap, and keeps a showing "(Power Up" message. Scenario 3 pays
under tech level 5, replaces another message for local row 2 and deals
from cursor 13 (15 becomes 4) into three hands, one with three copies
of card 7 and one holding 15. Scenario 4 pays only rows above the
player count with no message showing and deals from cursor 22, where
card 23 needs tech 2 and is skipped for a tech 0 team. The application
compares cash, allotted totals, kills, message fields, the deal counter
and cursor, the whole sprintf buffer, 0x66d1a0 and all 64 hand words.
All five matched.

Temporary builds failed for: no clamp at zero; subtracting the full
0x4afbe0; ignoring the local player in the checksum loop; swapped
history records; `&&` in the window wait; reading 0x8564ec before the
cursor poll; and clearing 47 rows. Dropping the second 0x4011a0 call
is not observable in single player, since both calls write the same
values with nothing in between. They also failed for: a checksum test
on 0x3f instead of 0x1f; storing zero instead of the CRC; paying at
exactly 50000; paying human rows under tech level zero; replacing a
showing power-up message; keeping row 0's kills; duration 401 + 2n;
not skipping cards above the team's tech; dropping the final
substitution; and filling every empty slot. Removing the first-pass
single-player substitution or changing the count overwrite at 0x417795
is not observable: the second pass substitutes every held card again
and its counts are locals.

Alerts, flame and input: every scenario resets the alarm, report ring,
redraw and input globals, fills the flame with (37i + 11 × scenario)
and 0x9d5ef0 with 7i + 3. Scenario 1 times out an alarm with no
sample, clamps raw coordinates in place and repeats key 0x10.
Scenario 2 clamps the alarm at zero, resets 0x7733f8, reads raw
coordinates, hands key 0x30 to 0x70e354 and starts a redraw at two.
Scenario 3 reports for two teams (one rank pointer null, one name past
45 bytes) and wraps the ring onto the read index, ends a redraw and
reads a key after −5 with EBP−4 written by the deal. Scenario 4
reports from row 4, wraps the effects cursor, clamps jittered bytes at
both ends and turns no key twice into −5. The application compares
all alert words, the 0x90a9d0 buffer, the whole ring, 0x8042d0, the
22 input and redraw words, the flame and its indices, and each poll.
The first run showed that 0x8528f0 lies inside the flame texture.

Temporary builds failed for: no clamp on the alarm; cooldown 2999;
the wrong report row bits; a rank string for the null pointer;
cutting at byte 44; not pushing the read index; the wrong 0x909500
bits; resetting at 3600; jitter floor 249; no ceiling; reporting at
150; flame threshold `>`; skipping the right edge; not clearing row
zero's neighbour; ember test `>=`; one extra cleared pair; rounding the
average; seeding row 30; skipping 0x9d5ef0; ending every redraw; a
press without the previous button; scanning shift; no −5; keeping the
key when 0x834fb0 is set; and dropping 0x8056c0. Saturating instead
of 16-bit bottom-row arithmetic is not observable with these
parameters, since only cells of at least 50 take that path.

Message queue: every scenario puts five entries in turn 5 (count
four: player 1 team 0, player 1 team 7, player 2, type 0x7f, and one
past the count) and three in turn 127 (team −1, team 3, team 0x100),
and fills 0x9d63b0. Scenario 1 makes the count negative and the
time-out counter negative, scenario 2 runs turn 127 and the counter,
scenario 3 clears a type and lands the counter on 25200, and scenario
4 passes the limit with a full outgoing queue. The application
compares the copied words, 0x71667c, the turn, both queue indices,
0x66d910, 0x9d63b0, both turns' entries, the counters and 0x671a20.

Temporary builds failed for: copying the wrong word; one record;
leaving 0x71667c clear; an unsigned count; dispatching type 0x7f;
keeping the player byte; keeping the turn; not clearing 0x9d63b0 or
the count; adding one more to the counter; an unsigned counter test;
clamping at 25200; a one-step full test; comparing only the team's
low byte; and no "ScrollMap()." record. The player test is not
observable with one player.

ScrollMap: two more scenarios (5 and 6) run the same base fixtures.
Every scenario points 0x4d7dd4 at 0xa580c0 with three commands
queued, sets a 20 × 13 view, the radar at (4, 4) and a packed table
((3i & 127) << 16 | (5i & 127)). Scenario 0 uses Tab, up and the
right edge while following a valid unit; 1 has already scrolled this
frame and follows a removed unit; 2 moves down to the limit and left
with a held button on the radar; 3 presses right, hits the left and
top edges below zero and toggles following; 4 meets the bottom edge
and the right limit with a full queue; 5 clicks the radar and then
presses Home far away; 6 drags on the radar and presses End while
following an enemy unit. Scenario 5 needs 0x4b6530/4 cleared because
the guest keeps scenario 4's checksum.

Temporary builds failed for every arrow key, both clamps, the edge
tests, the half-view centring, swapped radar axes, a click without the
previous button, the drag clearing, the hover reset, the Home offset,
distance and clamp, End, the step reset, the follow checks, Tab, the
command position and fields, and the final flag writes. Testing only
the team word for a removed unit is not observable unless the local
team is zero.

ReDrawRadar: three more scenarios (7–9). Every scenario seeds CRT rand
(0x4d97f0), the call trace, terrain classes (13i & 7), map colours
(7i + scenario), marks (9i & 31), visibility (5i & 7), influence words
(3i & 7), the 0xaa2820 remap (i ^ 0x5a) and shade table 55 (3i).
Scenarios 0 and 8 follow unit 0 with an enemy, a friend, a unit with
word +0xc clear and a hidden unit; 8 is jammed and near the origin,
with one unit on a /10 boundary for the jitter order. Scenario 1 uses
0x83e4d0 = 2, 4 idles while following, 5 jams mode 0, 7 jams the
influence radar and 9 idles past −120. The application compares
both radar grids, the rand state and the whole call trace.

Temporary builds failed for: no push or pop; scale >> 4; border 0x8d;
class threshold 6; swapped terrain axes; swapped jitter order (units
and terrain); no visibility test (the hidden unit has a zero divisor,
so the port faults first); the 63 offset; transposed shapes; one
shape for all teams; the speed colour index; skipping word +0xc;
counting the local team's influence; cap 17; showing hidden influence;
marks on hidden cells; ignoring 0x83e4d0 = 2 twice; treating 5 as
plainly visible; black 0x9e; rotation mask 0x3f; swapped jam draws;
no decrement; the −120 floor; the follow floor; and no ±640 range.

Triggers: every scenario resets unit 0's type, +0x688 and +0x98 first,
then sets effect 7 and data 4 on all three triggers. Scenario 1 fires
type 1 and sets 0x9e2d84 on a decay lattice with visible cells; 2 holds
type 1 with a team 99 unit; 3 fires type 3 into effect 4 (message and
ring); 4 has type 2; 5 holds type 3 because the last local unit is
outside; 6 fires type 4; 7 fires type 5 for type 13; 9 holds type 5 for
type 0. Temporary builds failed for: examining only two triggers;
team 98; letting an inside unit win; swapped rectangle bytes; a
>> 20 tile; one card; keeping type 4 or its effect; no +0x688 flag;
keeping the type 5 effect; no 0x9e2d84; the message duration; the ring
cut; decay to 4; the wrong decay column; and decay under 0x83e4d0 = 2.
The second frame mark repeats the first and is not observable.

Game speed: every scenario sets speed 2 with countdown 5 (no update),
except 1 (paused), 3 (speed −32768: none), 4 (countdown wraps below
zero), 6 and 9 (countdown 1), 7 (speed 0) and 8 (speed −1). Scenario 2
sets 0x5474a0 to 2. Temporary builds failed for: ignoring the pause; an
unsigned speed test; no decrement; 0x4d858c 13; keeping the draw list
count; and 0x5474a0 > 2. Negating the speed is observable only as the
number of updates, which the UpDateVehicles stop hides.

UpDateBuildings: every scenario clears four building rows, the tile
map 0x773450 and the per-team totals, fills depend.dat with 0x5a5a
except one gap (type 9, column 3, behind profile word 0xff) and
vdepend.dat with zero except 0x0ff0 (type 9, column 5), and puts
0x44 bytes in 0x754f80 and 0x66d3d0. The port check loads the
executable's tables without stuff.dat (`GameTables::Rules::defer`),
since the probe never runs the rule loader. Scenario 6 finishes a
type 9 (slot 0xffff, kind 2 timer, side 1 repair past half), digs a
mine, damages a side 1 mine below half while clamping its repair
timer at 18, and counts down a row with team zero. Scenario 7 adds a
shield of 1, finishes a type 9 whose 0x852b20 slot is already 7, runs
a repair without funds under a repair card for the shown team, and
skips a kind 3 row on an even frame. Scenario 8 digs a mine near
units with and without word +0xc, an HQ at distance 120 (144 with a
half instead of a quarter) and a type 9 row revealed only by its half width,
keeps a type 9 in state 1, never repairs a type 6, runs out of funds
for a team that is not shown, and masks the power warning with bit 8
of 0x6df3b0. Scenario 9 has no building rows (0x83a402 = −1). The
application compares all four rows, the totals, the status and
message lines, 0x834a80, 0x852b20, 0x754fb0, 0x6683f0, unit words
+0x650, 0x4c1dac and the tile map.

Temporary builds failed for 46 changes, including: the cheat for every
team; counting rows in state 1; swapped power words; shield tests at 1
and 5 and a /3 shield; 24 for a dig; type 8 instead of 9; keeping
0x66d3d0; bit 9 for the warning and ≥ for its test; reveal at 0x60,
without the half width, without word +0xc, with value 2 and with a
half instead of a quarter; counting down +0xc for live rows; the
reversed deficit; keeping an expired timer or stepping it by two; the
inverted kind 3 test; no record; unlocking without leaving state 1;
writing 0x852b20 over a set slot; ignoring a zero dependency;
unmasked vehicles; repairing type 6; no triple timer; clamp 17; funds
test 3; step / 200; charge 9; status duration 119 and for any team;
no damaged or side 1 tiles; row step 11; no "ReDrawArea()." entry; no
+0x64 copy; the callback keeping state 1, skipping 0x83a400 or
using 64 frames; the status split at 500; a 20-byte copy; message base
3n; and not leaving on an empty table.

UpDateVehicles: every scenario zeroes eight unit rows (the port
starts each scenario fresh), the occupancy grids 0x6d3920 and
0x83a4d0, light 0x672d80, redraw grids 0x668cf0 and 0x70e620, the
overlay 0x84a500 and the vent count, fills the influence sum with 1
and 0x804320 with 5, sets 0x6cc850 to 1 and three of the per-team
counters. Every live unit gets callback 0x452f10 or 0x457520 and
positive hit points. Scenario 6 runs five units: a type 3 under a
repair card that stamps effect 15 (0x18000, so the rounding shows),
takes a queued order and expires timed states 3 and 5 (state 0 stops
one above zero); a moving type 6 (sight 15) seen through its target
unit, with light near the cap and a countdown on a live row; a
resting carrier at index 2 whose callback clears +0x648; a moving
air unit with +0x6cc and two callback runs; and a row without team
counting +8 down. Marks of units 1 and 2 sit near unit 0. Scenario 7
has a carrier attack local building 1 with 0x9094ac = −1 and
0x8464ec = 3, raising the alarm. Scenario 8 runs the radar units and
skips one with flag 0x8000. Scenario 9 puts live unit 0 at cell (3, 3)
on terrain 3 with six vents: four cells away heating from 0, far
cooling from 31, unused, far but not due, near at the cap, and far at
zero. The application compares all eight unit rows, the grids, both
influence tables, 0x6df0f0/2, 0x4b97e8, row 2 of 0x6e75c0, 0x9094ac,
0x90a9c0, the counters, the overlay and the vent frames. Mutations:
all detected except three equivalents: the extra callback runs under
flags 1 and 0x400 (both ported callbacks are idempotent and only the
third run records) and swapping the sight fade indices (0x4bb738 is
symmetric).

UpDateEffects: every scenario sets 0x804310 to −1 and 0x90a26c to 20,
marks teams 1 and 3 in 0x9d6340 and fills 0x9e2550 with 1000 + team.
Scenario 9 runs three objects: one waiting with delay 10, one whose
unit (row 3) is gone and is released, and a type 4 animation that
ends and lowers the high index. The application compares sixteen
object slots, 0x804310, 0x8351d0, 0x80315e and 0x9e2550. Thirteen wiring
mutations are detected: the frame time, both copies of 0x804310, the
0x8351d0 increments, the reload, the 0x9e2550 charge on both paths,
the call itself and the ReDrawArea trace.

Drawing: every scenario sets the view origin 0x85e76a/0x85e768 to
(8, 6) on a 20 × 13 view, maps the inverse table 0x77b770 to
((i × 5) & 127, (i × 3) & 127), fills the draw queue (32 commands
with 0xab), the draw list arrays (0x668920, 0x70e430, 0x7534d0,
0x754bf0, 0x805a60, 0x8056d0, 0x753860, 0x7554d0, 0x804340,
0x70dc30, 0x6729c0), 0x71a170 and 0x66d620 with distinct bytes, sets
0x4d857c to 5 and gives the eleven overlay banks 0x70e360 the values
0x10000000 + slot with sizes 20 + 3 × slot and 30 + 5 × slot.
Buildings use eight rows. Scenario 5 draws rows 0–7 (sprite and map
tile banks, stale +0x40, radar stamps, dead-row restores and smoke)
with the camera at (45, 50), units 2–7 (one lowered by +0x668 = −7,
one dead, one beyond the view) and object slots 0–9 (pixels, type 30
sparks, a raised object and two players-3 markers), and overlay
cells for slots 0, 7 (width −27, so the halving rounds toward zero)
and 9, a 0xff cell on terrain 0, and cells on the last column and
row of the range. Scenario 2 hides the radar with two players;
scenario 3 shows a radar dot with 0x66cdc8 = 584, no units
(0x6e5b38 = −1) and a cell in column 0; scenario 7 puts a type 16
object on a seen cell in radar mode 2. Scenario 9, on terrain 3, has
a vent with heat 0x85, the fan (sprite 152, 0x6df3b0 = 20) and plain
terrain-3 cells. The application compares the queue, the draw list
arrays, 0x71a170, 0x66d620, 0x4af900 and 0x4d857c. Mutations:
DrawBuildings all detected except three equivalents (the smoke y
uses px & 15 and the x offset i & 15 only for multiples of 32, and the
view origin has no reader yet); DrawVehicles, DrawEffects (with the
pixel command 0x493700) and DrawBits all detected, after the
fixtures above were added for the survivors of a first run.

DrawSortedDrawList: after the scenario fixtures every unit row gets
draw callback 0x426f20 and every object slot without one 0x42ea20
(both a bare RET), so the original never calls null. Scenario 5 adds
mode 2 (see S102–105 for mode 1 status messages), local units
2 and 3 (one flagged with +0x26, words for 0x9d6010 with both signs
of +0x656), capital.bim 0x853024 with flag 1 on the slot 9 bank, a
type 13 object with altitude drawn from the bank at 0x7166b8, one at
the right edge, an on-screen smoke (type 26), and type 4 and 11
objects with +0x98. Scenario 8 draws a type 13 object on terrain 3;
scenario 9 sets the capital bank without its flag. The application
also compares 0x9d6880, 0x9d65b0 and 0x9d6010 and 128 queue commands.
Mutations: all detected except two equivalents (a dead listed object,
and clearing +0x65c, which DrawVehicles already cleared). Since the
stop moved to 0x418b1f, the final 0x4d8580 store of each unit is also
unobservable: 0x418b0b clears 0x4d8580 and the unit draw
callbacks are bare returns in this fixture.

0x4259d0: every scenario restores the initial .data of 0x4b5bc0..
0x4b5c14 and the 128 dwords at 0x4b5c20 (copied from a table in the
probe, which would otherwise outgrow its space), sets the fog bank
0x763370 and boom bank 0x66cdc0, fills the light list with 0x62 and
points 0x66cd44 at a 768-byte block of 0xe7 at 0x1a0000. Scenario 2
starts the table at 31; scenario 5 adds near objects of types 3, 35
(one delayed), 2 and 41, a type 11 past the boom frames and a type 37
unit with +0x9c; scenario 6 is variant 2 with a type 6 row, rows 14
cells from the view centre on each axis and a type 29 that ends the
object pass; scenario 7 ends the countdown into variant 3 and has
three type 35 objects; scenario 9 puts the clouds on both bounds. The
application compares the light list, the clouds, both tables,
0x4afbb4, 0x66cd60 and the palette block. Mutations: all detected
except the 199 cap and the 0x1f store to 0x4d858c, which 0x418b24
replaces with 0xe before anything reads it.

UpDateVisible 0x41ded0: every scenario fills 0x70e620 with 1 and the
second half of 0x672d80 with 0x101 words, plus words 1, 2 and 0x100 at
cells (70, 5..7), and sets 0x4af7a4 to 50 and 0x753414 to 91 so the
decay is due. Scenario 2 is mode 2, scenario 4 is one tick short (90),
scenario 6 has 0x4af7a4 = 0xfffffff0 and 0x753414 = 0x80000000 (due
only unsigned), and scenarios 8 and 9 are terrain 3. The application
compares 0x4af7a4 after the call trace index. Mutations: all detected
except the cap on the right edge, which the scroll makes unreachable.

UpDateBuildingPanel 0x41f090: every scenario sets the panel banks
(0x10000050.. and 0x10000060.. for 0x9d5a54..0x9d5a68), 0x4c1dd4 to
−1, 0x4af82c to 31, 0x9e2574 to 0x77 and 0x7fbe44 to −1, and clears
0x9d5aa0, 0x9d62e0, 0x9d49d0, 0x7733ae and 0x7733b2 (the guest keeps
memory between scenarios, so every global a fixture sets needs a
common reset). The application loads the font tables from legion.exe
and adds GameText rows 197..204, 211..214, 276, 277, 402, 403 and 423.
Scenario 1 hovers a queue slot while busy; scenario 3 hovers a slot
of a not busy player and picks it, has building icons for types 0, 5,
9, 13, 18 and 19 with bars in states 2, 4 and 0x388 and the icons at
y 467; scenario 4 presses button 0, scenario 6 shows button 3 in state
2 and scenario 7 presses button 1 after button 0; scenario 5 hovers
the side icon; scenarios 8 and 9 follow unit 0 on terrain 3 without
and with +0xc, and scenario 9 sets 0x5474a0 to 1. Raw cursor positions
avoid scenario 6, whose radar drag reads 0x7633a0 at the cursor. The
application compares 0x4af82c, 0x9e2574, 0x7fbe44, 0x8464e0 and
0x9d5aa0. The object slots filled and dumped are now 28, because the
0x4259d0 fixtures use slots up to 23 in scenario 5 and building smoke
goes to the next free slot; the +0xa0 default is set by a runtime
loop to keep the image below its import stubs. Mutations: all
detected except the queue tooltip without 0x9d49d0 (no free scenario
for the cursor), equivalents (the 0xe store at 0x418b46 after
0x418b24, the upper clamp of the 0x4654b0 bar, whose height is at
most zero then anyway) and text paths this routine cannot reach
(coloured and large text, a pen past 0x27f; the small font has no
glyph high byte and no negative advance). Moving the stop also made
three earlier mutants unobservable: the 0xe store at 0x418b24, the
"UpDateVisible()" text (UpDateBuildingPanel overwrites the same call
trace slot) and the building smoke offsets in `d-sy`/`d-offset`
(the base is a cell times 32, so `& 15` is zero for x and y).

0x418b78..0x4190bc: the probe originally stopped at 0x418c2f (UpDateLocalPlayer),
0x41909f (0x447d80) and 0x4190bc, and compares the command 0x773410,
0x9e2d80, 0x8564e0, 0x668910, 0x4af798, 0x4af79c, 0x9d49d0, 0x9d5ae8 and
0x90a2bc. Common setup now resets the command ring 0x671a20, 0x9d6310,
0x4aee00 and 0x90a27c, which the guest otherwise carries between
scenarios. Scenario 0 sets 0x9e2d84 and scenario 2 the local 0x9d6310
(both skip and clear a pick), scenario 3 sets 0x4aee00 while dragging,
scenario 6 releases team 2's 16-cell area order into a full ring (the
panel rewrites the local row, so slot 8 there runs the unit search
without a hit), scenario 8 a building order over building row 1 (moved
to 61,50) with the local 0x9d49d0 kept, and scenario 9 team 2's 32-cell
area order with a light at 0xfe, which clears 0x9d49d0. The port's
`forward` table is 0x7633a0 and `inverse` is 0x77b770. Mutations: 38 of
41 detected; survivors are the +8 building test and the column-zero
bound (no fixture) and the 0xfff mask (the table's low words are below
128).

0x4190bc..0x4199ac: the stop at 0x4190bc moved to 0x4190cb (0x4368a0,
reached by scenario 1 with 0x7ffe50), 0x4191d6 (the radar overlay,
scenario 0 with 0x762f54; scenario 2 sets 0x762f54 without 0x71a2d8) and
0x4199ac. 0x90a26c is 3 here: scenario 6's jam of 1 is cleared, scenario
8's 3 reaches exactly zero and scenario 9's 1000 scrambles a patterned
0x85a760 with 0x668cce = 1. 0x4af678 is compared. Mutations: all
detected except the two 0x4011a0 calls (they store the same flags as
the earlier marks of the step) and the overlay condition (the overlay
stop and 0x4199ac differ only by that mark).

The next stop was 0x419bc5. Scenarios 4 and 7 set 0x66d3a0 with no
pick: scenario 4 (full queue) shows 0x6df3d4, scenario 7 the menu
commands. GameText rows 9–12 are staged, row 12 with byte 0xb2, whose
glyph is 30 signed and −1 unsigned. That verified the large-font path of
0x4945a0 (zero-extended) against 0x4941f0 (sign-extended). Mutations:
all detected except the menu press (no scenario's cursor reaches a
row), the halving of a negative width, the first-byte rule of 0x4941f0
(byte 0 has glyph −1, so it is equivalent) and the large-font threshold
of 5000 (the menu uses 5200 and up).

DrawMessage: the stop moved to 0x419c36 (DrawMajorMessage), and 0x4b5b44
and 0x4ddb68 are compared. Scenario 2 has a fully typed message whose
timer reaches exactly zero and whose fade of 20 is clamped. Scenario 4
types past the end with a negative timer and a fade of 2, which goes
below zero. Scenario 6 has a one-byte message and a fade of −5.
Scenario 8 has text with 0x773408 clear. Scenario 9 runs at speed 1
(0x4afbe0) and types "Typing". Scenario 7's alert supplies a live
message. Mutations: all detected except the 0x1ff length limit (the
port models 500 bytes at 0x6df1b0).

DrawMajorMessage: the stop moved to 0x419c7d, after the
"DrawConsoleMessages()." record. That patch overwrites a cmp/jne pair
and the first byte of 0x419c81, which is reached only by fall-through.
0x4b5b48 is compared.
- Scenario 0 has a falling count of −3, which is clamped and ends the
  message.
- Scenario 2 has rising 12 and a duration of 4 that reaches exactly
  zero.
- Scenario 4 is inactive.
- Scenario 6 types while rising, with the sound.
- Scenario 7's alert posts its own message (rising 0, n = 17).
- Scenario 8 has falling exactly 12.
- Scenario 9 types while falling, at speed 1.

Mutations: all detected except the 2n + 12 = f boundary (no free
scenario). The probe image is 0xf994 of 0xffe0 bytes.

Console, radar view and credits: the stop moved to 0x41a097 (after the
"Draw Power" record). The age 0x4b5b4c, 0x6ccad8 and 0x9de400 are compared.
- The common reset sets an age of 0x1d0, displayed credits 3000 and a
  zero tick.
- Console rows:
  - Scenario 6 prints rows 3 and 0, the first fading at age 0x1d5, with
    0x5474a4 = 1.
  - Scenario 8 retires row 2 (age 0x1de).
  - Scenario 9 reaches exactly 0x1e0.
- Radar view:
  - Scenario 6 has column 0 at the near cell.
  - Scenario 7 has a negative near column, which hides the outline.
  - Scenario 9 has column 0x80 at the far cell.
- Credits:
  - Scenario 6 falls and clips (1010 → 1000).
  - Scenario 8 rises and clips, with the tick reaching exactly 100.
  - Scenario 9 clamps 1000000 and −5, with a negative tick.
  - Scenario 7 draws a negative amount.

Mutations: all detected except the equivalent ones: age ≥ 0x1d1 against
> 0x1d1 (both give x = 0x88), and the 0x803160 = 3 and 0x4d858c = 0x1e
stores, which are overwritten before anyone reads them.

Power, pointer, HUD timers, quit and surrender: the stop moved to
0x41a9a3. 0x90a274, 0x92ab54, 0x9d5ae0, 0x4c4e70, 0x4c4e74, 0x4b95fc,
0x4b9600, 0x9d5a70[8], 0x7533e0[8], 0x4b56f8, 0x90a270, 0x90aaf0, 0x9dbbf0
and the three ramp bytes 0x5492cf..d1 are compared.
- Every local player is team 1.
- Pointer types:

  | Scenario | 0x77b762 |
  |---|---|
  | S0 | 1 |
  | S2 | 2 |
  | S6 | 3 |
  | S7 | 4, with a kept pick 0x20 in team 3's row |
  | S8 | 5 |
  | S9 | 9, with an animation of 15 |

- Power: S2 makes the supply −1. S6 has equal use and supply. S8 caps
  the frame at 21. S9 has supply > use with bit 4.
- 0x9094ac and timers: S8 has 0x9094ac 0x4a, which ends at −1, and a
  local timer going negative. S6 has a local timer of 10. S9 has team 2's
  timer of 2.
- Clock: S6 has 21418, a remainder of 59 seconds. S8 has 25150; values
  past 25200 reach the time-out post at 0x418089, covered by S101.
- Notices:
  - S0: surrender at exactly 0xf0, with music −255 and the ramp at 0x40.
  - S2: quit with a zero timer.
  - S4: surrender at 0x136 with both earlier flags set.
  - S6: a timer of 7 with no notice.
  - GameText rows 13 "Time %d", 14 (79 × 'W') and 15 "Surrendered"
    were added.

Mutations: all detected except the equivalent or unreachable ones:
- elapsed > 0 against > 1 (the counter moves by 3 once positive);
- 0x4947d0's glyph-8 and negative-glyph paths (no clock character maps
  to them);
- the quit centring's signed halving (needs a width over 1410 pixels;
  79 × 17 is 1343).

The shared per-scenario setup now runs as two subroutines (`common_a`,
`common_b`) that read `scenario` instead of `\id`, and runs of three or
more byte stores became the `str` macro. The image shrank from 0xfd11
to 0x5773 bytes, so new scenarios now fit.

## State checksum comparison

Run `ctest --test-dir build -R '^check-state-checksum$' --output-on-failure`.
`checks/state_checksum.s` fills every byte from 0x4afa58 to 0x9e2db0
with the top byte of a mixed hash of its address and the scenario
(multiply by 0x9e3779b1, add scenario × 0x1000193, xor with itself
shifted right 15, multiply by 0x85ebca6b), so a field read at the wrong
offset sees other bytes. It sets the main cursor 0x90a27c to 0x2a5 +
scenario (the original masks it with 0x3ff) and unit and building
counts to (5, 3), (-1, -1), (0, 0) and (179, 99), then reports the
return value, 0x4b6530 and 0x4b6534. `checks/state_checksum.cpp` loads
the same bytes into the port's fields. All four matched.

A first fill that ended at 0x9e2570 left 0x9e2d90 untouched; the
plain multiplicative hash also repeated bytes at nearby addresses.
Temporary builds failed for: excluding the last unit; swapping unit
offsets 0x98 and 0x96; swapping building dwords 0x58 and 0x68; adding
0x5f0 to the old count; hashing 0x24 bytes of 0x9d5a20; swapping the
last two regions; and starting from zero.

The kill list, contracts and tech advance (stop 0x41bb12) add 0x9d6340,
0x7f7e00, 0x835260, 0x90aad0, 0x9e2d90, 0x9dbbd0, 0x9e2520 and 0x9e2550
per team and the main cursor 0x90a27c.
- Scenario order: 10..17 run before 0..9 in both the guest and the port.
  Guest memory persists between scenarios, so the late fixtures must
  not inherit S9's leaks (for example 0xa23510).
- Scenarios 14..17 address the call trace slot 0x30 + id ≥ 64, which
  the original writes into history slot id − 16 (see the memory map);
  the history comparison caught the masked port.
- Fixtures:

  | Scenario | Fixture |
  |---|---|
  | S0 | state 3 panel with a zero countdown |
  | S2 | kill list (0x83e4d0 = 2) with three teams |
  | S4 | new offer that falls to refusal (tech 1, 0x6df3b0 0x17ff, cash 30000) |
  | S6 | state 1 panel, building type 3, wide text |
  | S7 | state 3 cancel |
  | S8 | state 2 panel with payment 1 and countdown 5000 |
  | S9 | contract end with tech advance |
  | S10 | rich team, no offer |
  | S11 | 0x6df3b0 0x13ff, no offer |
  | S12 | contract end without advance |
  | S13 | contract end while the power-up message "(Power Upyz" shows |
  | S14 | state 1 with building count 0 (cancel) |
  | S15 | type 1 offer with no target building (cursor 3) |
  | S16 | type 3 offer (cursor 6, cash 60000) |
  | S17 | type 2 offer with the 10000 bonus (cursor 2) |

- GameText rows 19–31, 83, 85, 86 and 87 were added.

Mutations: all detected except:
- the target skip of the local player for i ≠ 1 (single player has only
  i = 1);
- the final 0x41e900 mark after a countdown clear (its row is already
  marked by the panel).

### End of the step (stop 0x41c818)

The stop at 0x41bb12 moved to the epilogue 0x41c818. Scenarios S10–S17,
S0, S2, S4 and S6–S9 run to the end; S1, S3 and S5 stop earlier.
`common_a` now resets 0x92ab20, 0x4dee74, 0x4e0080, 0x4deea0, 0x994978,
0x90a264, 0x835250 (dwords), 0x835034, 0x4b95e8, 0x4b95e4, 0x8574f8 and
0x6dd208 (words), 0x9d5a20, 0x6df160, 0x9e6400, 0x9e2db0, 0x804700 and
0x85e7d0, and fills 0x92ab60 with 0x5a. Without these resets, values
left by earlier scenarios reach later ones in the guest only. The
compares added after the history: 0x9d5a20, 0x92ab60, 0x9e2db0,
0x9e6400, 0x79fdf0 turns 7 and 96, the end dwords (0x6df3b0, 0x753414,
0x90a264, 0x4dee74, 0x4e0080, 0x92ab20, 0x4deea0, 0x994978, 0x835250),
the end words (0x835034, 0x4b95e8, 0x4b95e4, 0x8574f8, 0x6e5a60,
0x7ffe50, 0x71b3e2, 0x71b424) and per team 0x804700, 0x85e7d0 and
0x9d6310.

The census runs after `++0x6df3b0`, so the team it reads comes from the
incremented frame's low nibble (0x17ff gives team 1). Own-team fixtures
therefore use team 2. End fixtures: S10 HowToWin 0 with goal 200000;
S11 1; S12 2 with a building; S13 3 with buildings; S14 and S15 4 (with
and without 0x8349f0); S16 5; S17 6 with shift + Esc; S6 1; S7 2; S9 2
against team 3 (0x834f88 = 3); S8 3; S2 own team 1; S4 0x92ab20 = 0x1d,
plus a queued packet entry (type 0, 0x77 at 0x671a20 + 42 × 17 + 10).
S12 also sets 0x834f88 = 3 for the census.

Mutations of `finish_step` and `send_packets`: all detected except
f-b4 (equivalent at 0xb4), f-flag (0x6df3d4 is already set elsewhere),
p-mark2 (the second 0x4011a0 is unobservable in single player), k-shot
(equivalent on ported paths), sp-pkt3 (overwritten by the closing
header) and w-full (no full-strength escort fixture).

### Radar overlay (0x4191d6..0x4199a7)

The stop at 0x4191d6 was removed; the overlay runs in S4, S6, S8–S14 and
the new S18 (19 scenarios, S18 runs last). The whole draw queue is now
compared: both sides fill all 2048 commands with 0xab, and the guest
dumps 2048 × 28 bytes. The guest leaves stale commands behind, and S4's
queue is full, so the first 128 commands were not enough. GameText rows 7
("Target") and 8 ("Range %d") were added. `common_a` also resets the
box globals 0x9d6300, 0x909530, 0x909534, 0x994970, 0x994974, 0x90a9c8,
0x90a9c4, 0x9d6b5c and 0x9d6b58, and the indoor frames 0xa236a0,
0xa236b0, 0xa23840 and 0xa23510 (S9 leaked them into S18).
UpDateVisible rewrites 0x66da10 inside the camera view, so dot and
object fixtures use cells at column 64 and beyond.

| Scenario | Overlay fixture |
|---|---|
| S10 | moving box: 0x9d6300 = 0x20 with steps on all four corners |
| S11 | followed unit with a direct target (100, 50), shown on an odd frame |
| S12 | followed unit aiming through +0x48 at unit 2, shown on an even frame ("Target") |
| S13 | type 0x1b object while 0x6df3b0 = 0x5a (0x40 hides it) |
| S14 | selection list {3, 0}; unit 0 +0x46 = −1 hides unit 3's building (0x4193d7 bug) |
| S15 | the same with unit 0 +0x46 = 0, so unit 3 aims at building 1 |
| S8 | followed dead unit 0 with target (0, 0) |
| S9 | jammed dots, one at x = 127 + left that wraps |
| S18 | 0x6df3b0 = 0x106: cloaked, sight-hidden, flag-4, team 0x63, cell-5, team 0x5b dots and an object |

Getting S8 to match took two guest-only resets: S4's selection list
(0x6dd208, 0x6df160) had leaked into S8, which the debug hook at 0x419482
showed (the guest aimed from unit 3's position).

Radar mutations (26): all detected except the two stores to 0x4d858c
(0xe after the distance text and 0x1f before the frame). 0x4d858c is
never read in `legion.exe`, and 0x419d7f stores 0xe again later in the
step. After the fixture changes, the finish_step (54) and contract sets
were rerun and keep exactly the survivors listed above.

### UpDateComputerPlayers and the power-up drop

During the initial survey, the stop at 0x41909f was replaced by stops at 0x447dd3 (0x448390),
0x447f74 (0x448e00) and at the thirteen call sites of 0x46bec0's AI
callees (0x46bf93, 0x46c098, 0x46c0b2, 0x46c0e8, 0x46c158, 0x46c162,
0x46c16c, 0x46c176, 0x46c180, 0x46c19b, 0x46c1a8, 0x46c1b7, 0x46c2b0).
0x447d80 reuses EBP from 0x447e8b on and 0x46bec0 does too, so the original
probe saved the step's EBP at 0x190024 before jumping to 0x447d80.
These intermediate stops and the EBP trampoline have since been removed.
S33 now initializes a buildable map, invokes 0x447d80 in direct startup
mode and enters 0x416fe0. Each case clears 0x4b5b78 and the 320 serial
words at 0x853050. Without that reset the placement in S33 changes
building +0x30 in S75. Changing the initial x multiplier from seven
to six changes byte 6 at 0x70db40 in S33.
Earlier stops at 0x468761, 0x4687c6, 0x447e50 and 0x447fb5 went as
0x468740, the turn and 0x46bec0 were ported, and 0x46bf93, 0x46c098
and 0x46c0b2 went with 0x46b820, 0x46c300 and VehicleOrders 0x423710.
VehicleOrders stops at 0x423d14 (FindGoodDest). It can be reached from
ExecMessageQueue as well, before 0x447d80, so the call at 0x417dbb also
goes through a stub, `exec_enter`, that stores the step's EBP at
0x190024. The check now runs every pass inside one `try`, as a stop in
an early pass ends the guest's step too.

VehicleOrders is also called directly: in S48–S51 the guest fixture
pushes the six arguments and calls 0x423710 before the step, and the
check calls `legion::order_vehicle` at the same point (writes between
calls and the units' +0xc = 0 afterwards keep the step itself from
acting on them). During the step itself 0x71667c is 1 once
ExecMessageQueue returns, so orders from the AI become command 6;
the direct path of a step runs inside ExecMessageQueue (message type 6,
S54, S55). Every stop stub stores its address at 0x190020, and the
port maps its throw (or a normal end, 0x41c818) to the same address, so
the stop location is compared ("stop address"). The
port throws "Unported computer team ..." at the same two addresses. The
power-up stop (removed once 0x424d2b was ported; S21..S25 now set
0x834f88 = 1, because 0x424c20 divides by it) sat inside 0x424c20 at 0x424c3d, after its entry store of
0xb2 to 0x6e5b38 (the port's `create_unit` makes the same store before
throwing "Unported special creation at 0x424d2b"). The stub `drop` stops
only for team 0x2707: it restores the step's EBP from (EBP), saves the
step's EBP−4 (the pick) at 0x190014 and unwinds; other callers replay
`cmpw $0x2707,%si` and continue at 0x424c42. A first version stopped at
the call 0x41a990 and missed the 0x6e5b38 store, because 0x6e5b38 was not
compared; it is now. The check sets `power_up_stop` from the throw and
compares the port's EBP−4 (`MissionStep::ebp_4`) only then; otherwise
both sides report −1. Added compares: 0x8781e0 (7 dwords), 0x879cb0,
0x5bcd74, 0x4af8f8, 0x4af8fc, the pick and 0x6e5b38.
`common_a` resets 0x87aa30, 0x879cb0, 0x5bcd74, 0x8781e0, the seven
0x5bbd5c words, 0x4af8f8, 0x4af8fc, 0x190014..0x19001c and 0x9d6b70. The
last of these leaked into S22's kill list, whose count for team 1 came
from an earlier scenario.

| Scenario | Fixture |
|---|---|
| S3 | AI on, teams 2 (0x5bbd5c −1) and 3 (5) on frame 6; team 2's third call (count 2); power-up cell (32, 28) has ground 3 |
| S19 | frame 8, team 2 with 0x5bbd5c 0: stops at 0x447dd3 |
| S20 | frame 12 (& 7 ≠ 0, & 3 = 0), team 5's fourth call above 0x834f88: the turn passes to 6 |
| S26 | team 6's fourth call: the turn wraps to 1 |
| S27 | computer team 2's fourth call with empty lists; 0x70d860[2] = 7 (no reset); 0x46bec0 turn 5 with 0x5bb500 positive: the whole step runs and the turn passes to 3 |
| S28 | team 2 rates units 3 and 4 and its combined list (two units, building 7) against teams 1 and 3; range and band boundaries; stale row sums; units 0..6 (0x6e5b38 = 6) fill 0x5bbd54; stops at 0x46bf93 |
| S29 | team 2 rates units 5, 7 and 6 (+1 divisor, 0x400 boost, weight 1); combined list building 7, a kind 2 node reusing its position, a unit far away |
| S30 | team 3 = 0x834f88; 0x70d860[3] = −1 resets from 0x716640/0x716660; countdown 1 copies 0x8350d0; turn 1 at difficulty 5 resets 0x4b8b28: stops at 0x46c158 |
| S31 | team 1 = 0x803c40 (human): the turn passes to 2 |
| S32 | radar mode 2: reset and countdown, then return without the advance |
| S33 | 0x719fa4 = 2, 0x66ccf2 < 0x834f88, 0x716d70[3] = −1. Calls 0x448e00 and continues |
| S34 | as S33 with 0x66ccf2 = 0x834f88 and a negative countdown; turn 1 at difficulty 6 with 0x4b8b28 = −1 ((15 − 6) × 2 / 20 = 0 is not above the count 0): stops at 0x46c158 |
| S35 | as S33 in radar mode 2: returns before 0x448e00 |
| S36 | as S33 with 0x66ccf2 = 0 and 0x716d70[3] = 7: no 0x448e00; turn 5 with 0x5bb500 counted to 0: stops at 0x46c19b |
| S37–S42 | 0x46bec0 turns 0, 2, 3, 4, 7 and 6: stops at 0x46c0e8, 0x46c16c, 0x46c176, 0x46c180, 0x46c1b7, 0x46c1a8 |
| S43 | 0x875160 reaches 0x8753d0: stops at 0x46c2b0 |
| S44, S45 | the +0x37 pass: skipped nodes (state 2, unit +0x62 set), a first count, a second count in state 3 or 4 calling 0x46c300 for a team-1 unit (it returns), and a state-6 node |
| S47 | as S34 at difficulty 0 (limit 1 above the count 0): stops at 0x46c162 |
| S48 | VehicleOrders called directly with 0x71667c = 1: commands 6 for teams 1 (local), 2 (computer) and 3; early returns (unit −1, beyond 0x6e5b38, team 0x63, dead, order 2 to itself or for type 31, a dead target, the current order); with 0x4aee00 = 0 team 2 sends nothing |
| S49 | directly: orders 0x15, 0x29a and 0x29b (cash) |
| S50 | directly: the general path, the 0x75ba10 alarm, the 0x2a mobile special, bounds returns, +0x689 & 0x80 |
| S51 | directly: 0x20000 placement on a good and a bad cell, the final stores |
| S52, S53 | the AI path for a live unit: command 6 during the step |
| S54 | message type 6 during ExecMessageQueue: orders 2, 7 and 0x29a applied; unit −1, a dead unit and order 2 for type 31 skipped |
| S55 | message type 6 to a closed cell: FindGoodDest, stops at 0x423d14 |
| S46 | the first pass: state 6, state 1 with +0x18 = 0, state 1 with a 16.16 divide (new row of 0x666620), a unit exactly 0xa0 away (another row), and a live unit nearby (refreshes row 0, ordered to stop) |
| S21 | AI off; power-up countdown 4 with frame time 4; only (12, 4) has ground: the drop queues command 2 (0x424d2b) |
| S22 | radar mode 2, countdown 100 clamped to 0x32; 0x803c40 = 0x834f88 = 1 |
| S23 | as S21 at (52, 16), which 0x6d3920 marks |
| S24 | as S21 at (12, 24) with five power-ups |
| S25 | as S21 at (84, 24) with a type 0x1b object at (94, 30) |

The 0x468740 fixtures use pool nodes 6800..6805 (0x663c30), units 3..7
and building 7. The check builds a fresh `World` and `MissionStart` for
every scenario, while guest memory carries over; `common_a` already
zeroes units 0..7. So the probe saves the six pool nodes once and
`common_a` copies them back, and `common_a` also clears 0x87aa32, 0x66ccf2, 0x7ffe60, 0x9d5a70, and
0x6df3c0, 0x8350d0, 0x70d840, 0x70d860, 0x70db40, 0x716640, 0x716660
and 0x716d70. Added compares: the six nodes, 0x87aa32, the seven team
rows, 0x7ffe60, 0x6df3c0, 0x70d840, 0x70d860 and 0x70db40. The other
branch of the turn is reached with 0x719fa4 = 2: with 0x803c40 = 2
other parts of the step take multiplayer paths and the guest run ends
early. Hit points at unit +0x10 are 16.16; plain integers make 0x468300
return 0 and hide most of it.

S21–S25 skip UpDateLocalPlayer with 0x9e2d84 = 1. Each scenario draws a
different random cell, because the earlier parts of the step consume
the CRT state differently.

The early stop before 0x424c20 hid the type mapping and increment
of 0x4af8fc. The current probe follows the reservation and command
through 0x424d2b. S21–25 include the queued type and updated count.

The 0x468740, turn and 0x46bec0 mutants are kept in `scripts/mutants/`
(ct, rt, turn, ct2) and run with `python3 scripts/mutate.py SET`. With all
48 scenarios: ct 5 of 5 (its sixth, deleting the 0x468740 call, does not
build), turn 19 of 19, ct2 20 of 20, rt 24 of 26. The two rt survivors are
equivalent with the image's constants: a zero weight cannot occur
(0x4c0e16 = 60), and 0x4c0e12 (18) and 0x4c0e16 (60) both select class 0.

## Large probe traces

A scenario declaring `buffered_trace = (start, mib)` can write a
sequential reference into a file-backed QEMU RAM region in the temporary
directory. `trace_buffer.inc` receives the cursor and exclusive limit in
the reserved boot words 0x10fff0 and 0x10fff4. The guest checks bounds
before copying and reports its final cursor on port 0xe9. The host
checks the cursor, exact read length and exit code. The region must
follow all guest allocations as well as the image. Set
`LEGION_PROBE_STDIO=1` to send the same bytes via the debug port.
Both transports produced identical 73,928,788-byte references for
S0–79 with the same guest (SHA-256
`def6aae1cb44ccf81f9c01e016a29f09f2a0ec8e4541b0178125bbcb10ace4f3`).
Each comparison still executes the supplied PE anew.

## Selection checks

Run `python3 checks/mission_step.py build/legion gamedata`.
S80–85 reach 0x430e90 through 0x416fe0, with a selected team-99
tank, a group member, a friendly building under repair, an enemy with
a truncated label, a width-two building under repair and a partially
clipped building. Compare command bytes, unit and building records,
label scratch and redraw state including unchanged bytes. All seven
mutations in `scripts/mutants/selection.py` failed on their intended
paths, including the team change, colour thresholds and repair origin.

## Ground motion comparison

`python3 checks/ground_motion.py build/legion gamedata` compares
2,208 calls at 0x44e8d0. Check the complete unit, selected search row
header, turn count, command head and two command records. Cases include
ten unit types, all 64 headings, stopped and moving units, signed speed
changes, zero to seven ticks, indoor and outdoor obstructions, hostile
walls, target range and the X=0 edge. All eight changes in
`scripts/mutants/ground_motion.py` were detected.

## Ground path comparison

`python3 checks/ground_path.py build/legion gamedata` runs 111
searches in the original through 0x438fb0. Compare all 1,744 bytes of
unit zero and 12,020 bytes of its selected search row after **every**
call. The first non-free row is filled with 0x55 to expose stale reads
and extra writes. There are 1,575 calls, 96 reconstructed paths, two
phase-9999 failures and 13 cancellations or unavailable slots. Include
all slot indices, four corners, dead targets, a friendly mine stripe,
a moving blocker, the influence row across X = 54, attack ranges 31,
32 and 33, a maze over the length limit and 24 seeded obstacle maps.
All ten changes in `scripts/mutants/ground_path.py` were detected.

## Projectile comparison

`python3 checks/projectile.py build/legion gamedata` runs 1,306
cases against 0x42fac0, 0x42fda0, 0x42a140, 0x42bd90, command 14 at
0x445d11, 0x45ed00 and 0x42f2e0. Compare both buildings, four units,
fourteen effects, RNGs, tiles, five visibility grids, orders, cash,
rank, reports and draw commands. The result includes 678 orders,
174 unit credits and 181 team-2 cash awards. Ten additional attacker
numbers, 90 through 99, address the building counts at 0x834a80 through
the cash write. Both halves of the update are checked, including carry.
All eighteen changes in
`scripts/mutants/projectile.py` were detected. Moving the retry to a
quarter velocity required adding edge cases. Changing the terrain
replacement required varying the cell product through all eight indices.

## Particle and light comparison

`python3 checks/particle_light.py build/legion gamedata` calls
the table builder at 0x49776e and runs 165 frames from a two-colour
background. Compare every float bit, the CRT state, the 512 records
including expired particles, both scratch buffers and every RGB565
word. Exercise clipping, table reuse, exhaustion and wind. All eight
changes in `scripts/mutants/particle_light.py` were detected.

## Effect motion comparison

`python3 checks/effect_motion.py build/legion gamedata` calls
0x45b430, 0x42de70 and the sorted draw pass on 24 sequences of 80
frames. Vary the terrain, 0x5474a0, camera and table cursor, wrapping
the cursor and varying the delta from zero to seven. Compare the first
16 slots including released entries, queue bytes, counters and cursor
every frame and both redraw grids every eighth frame. Three copies of
effect 32 include a 150-tick delay and positions near the clipping edges
with a nonzero origin. All eleven changes
in `scripts/mutants/effect_motion.py` were detected.

## Emplacement comparison

`python3 checks/emplacement.py build/legion gamedata` calls 0x45a520
506 times across both sides of types 10 and 22. Compare the complete
building, both effect slots, 28 bytes around the stores through slot −1,
the high index, the main random cursor and all five lighting, sight and
redraw grids. The probe records channel, sample, level and pan at 0x46f6b0
after 0x416e20. Compare against the port's active voice. There were 252
successful shot allocations. All twelve changes in
`scripts/mutants/emplacement.py` were detected.

## Building service comparison

`python3 checks/repair.py build/legion gamedata` compares 140
calls at 0x458b40. Vary all eight starting indices, both building types,
the four edges, orders, balances, power, signed high index, hit points,
unit rule, active state and the 899/900 threshold. Compare the building,
all 16 units, the team's cash and the local completion message. All
seven changes in `scripts/mutants/repair.py` were detected.

## Factory comparison

`python3 checks/production.py build/legion gamedata` invokes
0x459a80 in the pinned PE with its initial unit table and the English
text rows. Compare 165 calls with three building records, both redraw
grids, cash, six upgrade counters, missiles, messages, all 180 unit
reservations, the temporary command and the complete 64-entry ring.
Vary timer and power, local and computer teams, cap equality, available
silos, blocked exits, command capacity, rally and quantities 1, 2 and
4. The sample device is off. All nine changes in
`scripts/mutants/production.py` were detected. In the campaign comparison
G1 and B1 first enter action 2 at frame 29 and reach order 1 at frame 53.

## Unit draw comparison

`python3 checks/unit_draw.py build/legion gamedata` runs the draw
callbacks through the PE table at 0x4c0858 + type × 76 + 0x40.
The 13,410 cases cover all 44 unit types on both sides. Supply
the same initial 0x6d0 bytes at slot 3, compare all returned bytes,
the marker index, mortar latch and every queued command. Compare both redraw grids
after the sequence. Each sprite pointer holds the VA of its own bank
variable to distinguish otherwise identical sprite calls. The command
storage survives each count reset. Vary facing, faction, altitude,
camera-relative edge positions, concealment, carrier orders, detail,
movement and troop animation. A separate series for type 16
carries the latch from flash 14 into flash 3 and order 3, then clears it.
Use different signed X and Y offsets at 0x9e5000 and 0x9e3c00 and a
nonzero viewport origin (12,19). The mech cases include every walking
pose and the 30/31 cooldown boundary. All 18 changes in
`scripts/mutants/unit_draw.py` were detected. S86–88 in
`check-mission-step` additionally cover the loaded carrier, loaded truck
and stationary troop through the step caller.

The map, XM, startup, reset, palette, panel, tile and loading guests
also use [buffered traces](#large-probe-traces). Keep the metadata
before the import stubs. The scalar mixer reads up to 0x200000.

### Continuous mission comparison

`python3 checks/live_loop.py build/legion gamedata` runs the pinned
PE from 0x4515e9 without replacing mission logic. See the [initial G11
survey](live-loop-plan.md) for the files, addresses, input and clock.
The guest supplies the local profile, CRT time and display boundary,
including separate back and primary surfaces. The C++ comparison uses
`MissionRuntime`, shared with `--mission G11`. It supplies the same
options directly so local Siege.ini edits cannot alter the reference.

Compare each of 313 startup unlocks at 640×480 RGB565, elapsed time
and poll count through the return at 0x451650 (7,546 ms, 8,186 polls).
Compare allocation presence and translate only graphics pointers using
the returned slot table. At 0x41d209 after each of 1,200 iterations
check the scheduler, clocks, key comparison operand, input, AI turn,
state CRC and length, CRT and both table RNG cursors, fog and particle
state and every byte of each 28-byte command. Check the complete primary
surface, adjacent palette, seven AI rows, first 32 AI nodes, 180 units
and 800 buildings at startup, every iteration through 120, every 16th
thereafter and at the end. The trace is 404,355,760 bytes. The SDL
`window-mission` test separately reads back 315 startup and 120 mission
surfaces with sound enabled. It runs with a virtual clock and no hardware.

`python3 checks/campaign_loop.py build/legion gamedata G1 B1`
runs the same guest with a different mission and side and prefixes
the trace with these two words. G1 and B1 run through their natural
endings at 3,157 and 3,464 iterations with the idle cursor.
Changing Y velocity by one changed unit 5 at iteration 58 of G1.
The default set also runs B7. Translate the two building sprite fields
through the same allocation table as commands. A one-frame offset in
the turret image changed building 9 at iteration 2 of B7.
The set also covers B3, G7, G6, G4, G14 and B2 through iteration
1,200 and G2 through 2,400. Separate comparisons covered all thirty campaign entries. The
fixed inputs cover startup and idle play. Check every command queue,
clock and random state, plus complete record and display snapshots at
iterations 1–120, every sixteenth iteration and the last iteration. Restoring the old high object index dropped the power plant effect
in B3. Dropping the second pixel of a short shaded span changed G7 and
substituting the initial side colours changed B2. All five changes in
`scripts/mutants/campaign_loop.py` were detected.

All ten changes in `scripts/mutants/live_loop.py` were detected, including
the second-frame stack operand, clipping at (0,416), fog at (34,0),
a unit turn at frame 43 and the binary32 velocity at frame 79.

### Alternate language and bitmaps

`checks/language.s` calls the original window procedure for all 16
subsets of J/I/V/E, a second held chord and a partial release. It
compares the controls after 0x475740 and 0x476160, including duplicate
IDs, and all text bytes after both reloads. The four path builders run
with selectors 0–4. See [alternate text](executable-survey.md#alternate-text-and-missions).
`check-map` opens a second text stream at 0x182040 for the translated
pass. `check-startup` supplies the corresponding integer and string
entries for all 39 cases. The default and alternate runs have separate
guest images. All five language mutations were detected.

`checks/bitmap.s` appends eight 0x497270 calls to `check-assets`, each
in a fresh image. The adapter rewinds a fully buffered stream and can
fail the first or both opens. Use a 0xa5a5-filled surface to detect a
write to row zero. Compare the 54-byte header and 64 bytes of the
fallback filename buffer as well as every RGB565 word. All five bitmap
mutations were detected, including the channel shifts at word 5805.

### Reduced graphics with controlled mappings

The original file-bounded cases above remain in both checks.
`GraphicMemory::mapped` exposes a contiguous tail only for explicitly
mapped arenas. No host bounds violation or read of arbitrary memory is
needed. `check-tiles` repeats terrain 2 at res=1 with arenas starting
at 0x2000000 and filled with 0xa5 before allocation. With 8 MiB the
first pair outside the arena starts at bank offset 8,060,160. With
96 MiB the original returns to 0x4103b4. Compare every byte through
16 bytes after the last store, including 20,209,934 bytes preceding
the first difference when the last row is deliberately omitted.

`check-panels` now has 20 cases. The additional four start with an
8 MiB zeroed arena and use the earlier side, capital and terrain rules.
Keep the GUNANIM alias and guard both pixel reads. Record the first
unavailable byte relative to 0x71669c and its instruction, then compare
all memory from that bank to the end of the arena and all earlier blocks.

| Terrain | Bank offset in arena | First unavailable byte in bank | Instruction |
|---|---:|---:|---|
| 0 | 2,997,030 | 5,391,578 | 0x4085d8 |
| 1 | 2,964,318 | 5,424,290 | 0x4085e0 |
| 2 | 2,997,030 | 5,391,578 | 0x4085e0 |
| 3 | 2,911,282 | 5,477,326 | 0x4085d8 |

All six changes in `tile_tails.py` and `sprite_tails.py` under
`scripts/mutants` failed the comparison. These observations describe
the supplied memory layouts. There is no evidence that a native
Windows heap would allow the same accesses.

## Save and reload comparison

Run `ctest --test-dir build -R 'check-save|check-slot-startup' --output-on-failure`.
The reference is generated on every run. `checks/save.py` independently recovers
the addresses and byte counts of the 310 reads and writes from the PE's call
instructions. See [file layout and code](save-format.md). The guest supplies
six memory-backed CRT handles plus close/delete adapters. Compression, expansion,
writes and reads through the CRT, the three callback repair loops and radar
refresh all execute in the PE.

`check-save` compares all file names and modes, the dictionary, temporary file,
compressed slot and every state span in order, including the sixteen repeated
ranges. Cases 0–4 and 6 use stamped fields, long or empty names, active,
inactive and out-of-range-of-the-loop rows, conflicting repeated fields,
a corrupt signature, a missing slot, a failed reopen and a jammed radar.
Case 5 enters the real loop as in `check-live-loop`, writes slot 7 named
`Field test` after iteration 120, erases the saved fields, reloads and compares
state, RNGs, checksum, commands and every displayed pixel through iteration
124. The uncompressed payload of 2,334,050 bytes has SHA-256
`c3a6aa3c2d3cb3359ff58c9c6dc65e5278a4c289fd60e90a16f96ebe4ab5249b`.
The stored slot is 343,116 bytes. The C++ disk round trip uses a temporary
mixed-case directory. The installation is read-only throughout these checks.

`check-slot-startup` regenerates the PE slot, starts the campaign caller with
mission 1 and slot 7 and takes all five reads of the G11 state. It compares
315 startup unlocks and 120 full iterations, including the first display
after loading, all five slot opens and temporary deletions and the final
0xffff slot. It then runs `--smoke-load` with the installed settings in an
isolated directory, checks the SDL dummy driver's readback and ensures the
slot bytes survived unchanged. The PE runs with sound disabled. The SDL
run also exercises the installed sound setting.

The seven mutations in `scripts/mutants/save.py` change the flag bit order,
dictionary index, label limit, inclusive repair bound, effect callback width,
selection reset length and repeated dword. All were detected. Omitting
the third read in `slot_startup.py` drops the read count to four. Omitting
the final slot clear leaves 7 in the selection.

The missing-HQ comparison itself needs a separate placement fixture.
Inverting its comparison had no visible effect during the live reload.
`check-mission-step` S89 repeats S75's direct placement for team 2 with
HQ −1 and a 2 dword at 0x805d10. S90 changes only its high word to one.
The placement succeeds in S89 and fails in S90. Inverting the branch
fails S89, and reading a word fails S90 on the team's cash balance.

## Save and reload after orders

Run `ctest --test-dir build -R '^check-save-orders$' --output-on-failure`.
It covers B15:0, G2:0, G1:0, G4:0 and B2:2. To change missions or
[order variants](#campaign-order-matrix), run
`python3 checks/save_orders.py build/legion gamedata B15:0 G2:0 G3:0`.

The PE starts at 0x4515e9 and plays through frame 120. Then 0x4321f0
writes `Field test` to slot 7. The probe fills the saved ranges with
0xa5 and calls 0x433a60. Compare the temporary and compressed files,
both predictors, the 310 restored spans, resets, radar and file
operations. For frames 121–240 supply the remaining orders and compare
all spans, random state, checksum, commands and every displayed pixel.
The port also writes and reopens the file in a temporary installation.

Reuse the actual PE slot for a second, fresh PE startup. Check all
five reads, the startup displays and 120 iterations with no further
orders. Finally launch the SDL executable with `--smoke-load 7` and
again via the main menu. Both use a private `DaTa/sAVe7.Sav`, the
installed sound settings and dummy drivers. Check surface readback,
the unchanged slot and removal of `save.tmp`. The PE runs with sound
off. In B15 the direct route showed 379 startup surfaces and the menu
route added 21 before the same 120 gameplay surfaces.

| Sequence | Slot bytes | First difference before repair |
|---|---:|---|
| B15:0 | 356,538 | Building 7's current and previous animation addresses |
| G2:0 | 349,037 | Coordinate count 5 after briefing |
| G3:0 | 360,421 | Coordinate count 3 after briefing |

See [the two saved fields](memory-map.md#campaign-state-in-a-live-slot)
and [the stream layout](save-format.md#ordered-state-spans).

## Loading another mission through options

Run `ctest --test-dir build -R '^check-switch-slot$' --output-on-failure`
for B15:0 and G2:0, or choose a different destination with
`python3 checks/switch_slot.py build/legion gamedata B2:2 G4:0`.

1. Run [the save comparison](#save-and-reload-after-orders) for the
   destination. Install the resulting bytes in the third row of a
   temporary load dialog. The file itself carries no slot number.
2. Use [the front menu guest](#defeat-and-retry) to select G1. Pass its
   1,056 bytes to the second guest. Keep this guest running across both
   missions. The original and SDL use sound off for this comparison.
3. Press Escape after frame 20. Supply mouse down and up at (320, 217)
   and (320, 245) on consecutive updates at 0x476aa0. In the SDL run
   queue the same events through the normal application. The original
   dialog picks the slot. The probe changes the profile and briefing
   inputs after the last G1 submission.
4. Compare 21 G1 and 120 resumed submissions. Check timing, random
   state, checksum, outcome, camera, allegiance, teams, all 180 units,
   800 buildings, 220 effects and every displayed pixel in these frames.
   Verify the five opens, deletions, bank counts, side, map and final
   slot. Check the on-disk slot and absence of a leftover temporary file.

The [allocation counts](memory-map.md#loading-a-slot-during-a-mission)
explain the failed G1 to B15 load. The switch now reaches B15 on map
34. The G2 case resumes on map 1. This comparison covers submissions
on both sides of the dialog. See [in-game options](#in-game-options)
for the individual dialog draws and controls.

## Slot dialog comparison

`check-menu` runs 0x40e1d0 and 0x40e340 with nine scripts. The guest
executes the actual menu, WS1 decoding, sprite blits, input pumps,
keyboard editing and display routines. It has per-open CRT streams for
each concurrent Tease movie. Reusing a single stream header corrupts
the bottom right plane at the twentieth update under seed 42. The
guest supplies slot labels, DirectDraw locks, PeekMessage and cursor
coordinates. It records the two click calls and the slot and label
at 0x4321f0. The separate [save test](#save-and-reload-comparison)
runs that writer through disk-format output.

The comparison checks all 50 control records after every update, the
parallel flags, text buffers, focus, key state, log positions, movie
indices, CRT state, sleep totals and every pixel of all 104 primary
unlocks. It covers slots 0, 3, 9, the unopened slot 4, the extra read
at slot 10, empty and overlong edits, Cancel, Escape, simultaneous and
held scans, shifts, extended keys, Backspace and release without an
initial hit. All eleven mutations in `scripts/mutants/menu.py` failed.

## Front menu comparison

`check-front-menu` starts at 0x40d910. Thirteen scripts exercise both
sides, the inclusive crest edges and four misses, slot acceptance and
cancellation, the alternate language, all four CPU flag pairs, missing
media, retry, bypass, exit, the sound selectors and slider drags. The
probe supplies input at 0x476aa0 and compares the 232 primary unlocks
across 82 updates. It also compares the control records, all text rows,
the log ring, CRT state, the shared crest palette, sleep and poll counts,
click and device arguments and the ten profile writes. The profile
adapter runs on a temporary mixed-case file and preserves unrelated
keys. All eleven changes in `scripts/mutants/front_menu.py` were detected.

## Opening audio

Run `ctest --test-dir build -V -R '^check-opening-audio$'` or
`python3 checks/opening_audio.py build/legion gamedata 6` for
the uninterrupted intro alone. Each case runs the executable's
startup settings reads and 0x450de0 up to the mission or final
credit. The clock supplies 100 ms between movie samples and
advances by the original Sleep durations. Each timeSetEvent call
starts a fresh 125 ms period. The game can close a device before
its first callback. The PE calls 0x4864f7 at every due timer.

Compare the PCM format, initial ring, loaded flag, cursors, tick
and tick remainder at device creation. Compare the final callback
count on close. At each timer compare the played interval with
the SDL stream, both volume ramps, the voice and music cursors,
tick state and every byte in the ring. The comparison uses the
same `play_front_audio` path as the SDL application. It also checks
the [front menu](#front-menu-comparison) and RGB565 surfaces.

| Case | Route | Hz / mode | Music / effects | Devices | Callbacks | RGB565 surfaces |
|---:|---|---|---|---:|---:|---:|
| 0 | Enter and Legion | 44000 / 3 | 64 / 64 | 6 | 68 | 26 |
| 1 | Click and Chosen | 44000 / 3 | 64 / 64 | 6 | 69 | 27 |
| 2 | Exit | 44000 / 3 | 64 / 64 | 6 | 89 | 16 |
| 3 | Enter and Legion | 11025 / 0 | 128 / 0 | 6 | 68 | 26 |
| 4 | Enter and Chosen | 22050 / 1 | 25 / 107 | 6 | 68 | 26 |
| 5 | Options and Exit | 22050 / 2 | 0 / 128 | 9 | 92 | 37 |
| 6 | Full intro and Legion | 44000 / 3 | 64 / 64 | 6 | 1784 | 2172 |

Cases 0–5 cancel the movie at the 600 ms sample. Case 6 checks
39,337,196 bytes submitted by SDL and 314,697,600 bytes of ring
state. All five changes in `scripts/mutants/opening_audio.py`
were detected. Dropping the tick remainder changed 560 to zero
before the title. Skipping the first idle device after the intro
reached the title with the wrong module flag. See [the device
sequence](memory-map.md#opening-device-sequence).

## Startup through the main menu

`check-front-startup` runs the original's two [debug settings blocks](memory-map.md#campaign-clock-and-startup-settings)
and enters 0x450de0(0) with UseSound=0. The PE executes the 500 ms
wait, both network loads, audio setup and the first text load before
the opening at 0x4510b5. The Windows adapters supply a drive root,
profile replies, loose files, no data.dat archive and an RGB565
display. The timer advances 100 ms per movie read and supplies Escape
after five pictures.
The guest uses the opening BMP, real WS1 data for the decoder and its
initial refills, and the XM existence check. The four traces end at
0x4515a7 (G1, B1 or slot 3) or 0x451766 (exit). They compare all 90
primary unlocks, input pumps, sleeps, logs, controls, text, profile calls,
palette, CRT and music selection. Six additional G1 starts use the
[profile table](#campaign-clocks-and-settings) and compare 27 unlocks
each. All ten runs compare both the wait before 0x451096 and total
sleep. They also compare 1,024 bytes at 0x5927b0, including the
PAL2.COL conversion and its cleared second half. The subsequent
PAL1.COL load supplies the drawn pointer. `scripts/mutants/front_startup.py`
includes deliberate changes to both the initial wait and terrain. The SDL dummy run `window-launch` uses
the real device stream callback on a scripted clock, queues key and button
events, reads back all displayed pixels and edits an isolated profile.
`check-slot-startup` additionally selects a PE-written slot through this
path and runs 120 mission frames. A real Windows display and device
schedule are outside these checks.

The menu audio comparison now includes 0x46f5d0 with a pending click.
It requests (22050,3), (11000,1), (44000,3) and (44000,3) again, checking
both volume ramps, device offsets, clock, played PCM and the full ring
checksum after eight callbacks each. Together with fresh and transitioned
entry this gives 140 callbacks per run. All 24 initial combinations in
`check-wave-formats` passed. The five edits in `scripts/mutants/reopen.py`
changed the very next ramp, timer or PCM comparison.

## Unit removal comparison

`check-removal` calls 0x4210c0, 0x42d420 and 0x4678d0 in 258 cases.
The trace includes six unit records, mixed lists of buildings and
units, all groups, reservation words, both occupancy maps, the map
tiles, redraws, counters, command payload and the first twenty effects.
Six orders, 1,674 effects and sixteen replacements matched. All fifteen
changes in `scripts/mutants/removal.py` changed the comparison.

## Fragment and fire comparison

`check-fragments` invokes 0x45b430 and the sorted draw pass in eighteen
sequences of eighty frames. It compares the first 64 slots, both random
sources, burn counter, smoke count, redraw grids and draw commands.
`check-fire-span` invokes 0x4977db then 0x499c50 in mode 12, using all
256 packed byte values, clipped edges, zero length and odd tails. Both
scratch arrays and every surface pixel matched in 74 cases. The eleven
edits in `scripts/mutants/fragments.py` and six in `scripts/mutants/fire_span.py`
were detected. The ordinary G6 startup also matched through 1,200 frames.

## Weapon comparison

`check-weapon` invokes 0x43efb0 or 0x454d20 for 1,302 cases. It
compares the complete shooter, target, building, 24 effect records,
RNG cursors, sound owners, cooldowns, history, reports, command payloads
and path release. The run created 1,790 effects and 234 orders.

`check-shots` adds `--shots` to the projectile probe. It initializes
the laser latch as at 0x4954f0, runs 0x45b430 and draws the first slot
if active. The 1,164 cases include 760 damage orders. Every draw
command and emitted smoke record is compared. `check-ray` compares
all pixels and random state for 151 clipped and recursive lines.
Changing the laser crater condition initially passed with the raw
allocator latch. Reproducing its launch-time clear exposed the change
in case 58. All 18 weapon, 14 shot and 8 ray mutations were detected.

## Demolition comparison

`python3 checks/demolition.py build/legion gamedata` runs the installed
0x4207a0, 0x420240 and 0x42ccc0 against 450 combinations of building,
side, terrain, owner, camera and effects settings. It compares the team
and building rows, the tile layer, light, passability, both redraw maps,
wreck records, the two RNG streams, orders, reports, sound channel source
and object records. The traces contain 5,042 effects, 14 orders and 82
reports. A controlled hole and apron in the second type 22 footprint
catch an otherwise invisible change to the mask test. All fourteen
changes in `scripts/mutants/demolition.py` were detected. The separate
effect-motion comparison follows type 32 through release.

## Mission end comparison

`python3 checks/mission_step.py build/legion gamedata` runs 115 steps
from 0x416fe0. S91–93 enter the final phase with 59, 3 and 2 ticks left.
The last unit lies beyond the high index. The checks include the retained
HQ rectangle, both redraw maps, the draw queue and the difference between
a zero and negative result. S94–105 receive commands 20, 50, 99 and 101
and exercise the local timeout and mode 1 posts. The outgoing stack
tail starts at 0x2a in these cases. They check the local commands and
accounting only. There is no network peer.

S106–111 fire trigger effect 4 for each row at 0x4b5668. They cover an
occupied cell, impassable land, the right map edge, alternate side and
two empty rows. S112 presses the last armed self-destruct button, S113
receives command 2 with type 166, and S114 checks active versus inactive
team members at 0x445e40. All seventeen changes in
`scripts/mutants/ending.py` were detected.

### Local player comparison

```sh
python3 checks/player_controls.py build/legion gamedata select orders
python3 checks/orders_loop.py build/legion gamedata
```

`player_fields.inc` gives the original addresses, widths and portable
fields. Each scenario loads these ranges in the guest and captures all
of them before and after a real call to 0x45f3a0. The two initial groups
cover 558 selection inputs and 545 selected-unit inputs. They vary
both owners, sides, fog, clipping, cloaking, group holes, right clicks,
held commands, abilities, weapon icons, ground, radar and modifiers.
Checks include all five unit and three building records in the fixture,
the command ring, call log, effects cursor, redraw grids and draw bytes.
All 14 mutations in `player_controls.py` and 17 in `player_orders.py`
under `scripts/mutants/` were detected.

`orders_loop.s` includes the continuous mission probe. The G1 script
changes raw window words and scan codes between frames and supplies
the same position to GetCursorPos. The PE retains its own button and
key translation. The portable run feeds the identical script to
`MissionRuntime::advance`. The first 120 frames compare both the full
command stream and every displayed RGB565 pixel, with the entire
outgoing order ring and selection array. Unit zero is selected at
frame 6. The first order uses the press at (305,260) on frame 10,
even after motion to (335,260). Three units are selected on frame 24
and recalled at 50. The camera moves from (74,67) to (70,66) at 65.
All five `scripts/mutants/orders_loop.py` changes failed on the affected
frame, including a highlight change at 11 and a destination change at 14.

### Construction comparison

```sh
python3 checks/player_controls.py build/legion gamedata deploy building factories
python3 checks/orders_loop.py build/legion gamedata construction
python3 checks/mission_step.py build/legion gamedata
```

The isolated 0x45f3a0 calls exercise 469 deployment cases (9,871 draws,
136 orders), 404 building cases (3,421 draws, 105 orders) and 544
production cases (26,926 draws, 187 orders). S115–120 receive messages
8–10 through 0x416fe0. All 42 changes in the placement, building and
factory control mutation sets and the three in `building_messages.py`
were detected.

The G1 input table follows the mission and frame count with six words
per frame, X, Y, left, right, key and modifier. In each replay the PE
and port now compare the selection, outgoing ring, production state
and 81,920 bytes of land, occupancy and ownership on every frame.
Draw commands and RNG state are checked throughout. Full units,
buildings and displayed pixels are checked through frame 120, then
every 16 frames and at the last submission.

The 580-frame construction run tries deployment, moves, deploys again
and removes the base vehicle at 80. The HQ is placed at 81. Build the
plant at 109, try a blocked preview on it at 174 and place the factory
at 179. R is pressed at 312. The drag at 320–324 orders type 14 and
sets a rally point at (86,78), followed by pause and resume at 331 and
340. A separate 187-site sweep first exposed the stale land at frame
213, command 79, byte 12. Comparing the grid catches it as soon as the
HQ is placed. All five `scripts/mutants/construction.py` changes failed.

### Shift drag and chat

`check-orders-loop` includes messages, empty and scrolled. The tap after
0x418b24 records the four bytes at ESP−0x4c, before the player update.
G1 first differed at frame 9 with a primary of 2576 and count zero.
Panning off-map in B1 leaves primary zero and count 133 at frame 34.
Scrolling back exercises the adjacent selection reads on frame 42.
All three streams match through frame 120. Each of the four changes in
`scripts/mutants/drag.py` fails the replay. `check-player-chat` also
runs 275 inputs through the local control routine with 4,944 draws
and 25 outgoing orders. All 13 mutations in `player_chat.py` failed.

### In-game options

`check-mission-options` runs 0x41c860 through the real menu, with the
display, file and sound boundaries recorded. Eleven cases cover both
depths and resolutions, sound enabled and disabled, return, saving,
loading, restart, quit, exit and editing settings. Compare the
thumbnail, surfaces, requested audio and slot operations, INI writes,
palette, restored timers and the caller's flags. Terrain 2 on missions
3, 9 and 12 reads pal1.col with pal3.xfd. All 15 changes in
`scripts/mutants/mission_options.py` fail. `window-launch` uses a private
data directory, settings file and SDL queue. Escape on iteration 20,
slot 3 named A, a rate change and resume produced 40 dialog surfaces
and 120 gameplay surfaces. The saved file reopens for 120 more.

### Mission transitions

`check-mission-flow` returns through the original caller at 0x45165b.
A tap after the loop prologue enters 0x41d217. Thirteen runs record
the profile request, RGB565 flips and final back buffer, music requests,
clock reads, waits and branch target. The test names the music calls at
their entry points. It covers sound on and off, both depths, both movie
tables, clamping, a local allegiance different from the campaign side,
both final victories and restart, load, quit and exit. All 13 changes
in `scripts/mutants/mission_flow.py` failed.

`check-mission-clear` writes 0xa5 throughout the 310 ranges recovered
from the PE's file calls. 0x435580 and 0x446450 run intact. Compare all
2,366,850 bytes including the eight work flags and 16,384 reservations.
`check-map` requests mission 16 after 15 on both sides in both languages
and checks the mission number, raw and processed layers and briefing.
All four reset mutations and a change to the retry number failed.

`check-restart-loop` runs G11 for 20 ordinary submissions then supplies
the restart decision from the dialog. `check-next-loop` sets the victory
flag and timer 480 after 19 submissions, so the original 0x41c71a must
increment the number on the next step. Supply Escape after five movie
pictures. Observe the retired bank table, caller state, deck, campaign
cycle and clock. Compare every subsequent startup and briefing flip and
120 ordinary iterations, including commands, records and primary pixels.
The queue comparison resolves retained addresses through the old table
until a command writes a new bank. Changing the lock, progress counter,
deck, history, old command bytes, movie selection, cycle or mission number
each caused a mismatch.

The default `check-next-loop` covers G11, G4 and B1. Run
`python3 checks/next_loop.py build/legion gamedata B10` for one
pair. To check all 28 nonfinal handoffs, configure CMake with
`-DLEGION_TRANSITION_TESTS=ON` and use `ctest --test-dir build -L transitions`.
All 28 matched. This label also runs the [same pairs with audio](#effects-before-the-first-timer).
The driver looks up the following mission by section name.
The multiplayer sections in Missions.ini interrupt the campaign sequence.
For a victory earned by playing, see [B10](#victory-through-player-input).

`window-launch` exercises restart, slot 3 reload, Quit Mission and Exit
Program with synthetic SDL events. For defeat, victory and final victory
the script supplies the last notice tick. G1 repeats or advances to G2.
G15 returns through four credits to the front menu. The transition uses
five, ten or eighteen presented surfaces before the next screen. Sharing
the lock state also removes one redundant flip on entering options.

### Display recovery

`check-focus-restore` spans 0x417069 to 0x417214 in the PE. The host
restores focus on the first Sleep(0) and clears minimization on the
third. Nine inputs include an already active window, an outstanding
inhibit of one without a wait, and an inhibit of two that skips the
reload. Compare the sleep count, fresh baseline 0xfffeabcd, speed,
elapsed time, display flags, palette bytes, variants, XFD and shade
tables. The SDL launch test delivers focus and minimize events, then
focus and restore, and checks the simulation flags and 120 surfaces.
Deliberate changes to the two wait and inhibit conditions, elapsed
time, baseline, palette selection and shift were all detected.

### Movie and soundtrack comparison

`check-movie-audio` starts at 0x40e480 and runs to return. This probe
keeps the original CRT file reads for WS1. Only the tracker call sites
0x489f0c and 0x489f25 switch to the library's memory input routines.
The loose-file adapter, heap, display, device, input and elapsed time
are supplied by the harness. At each clock read after the first,
advance 100 ms and service each elapsed 125 ms waveOut interval.
Advance the same device clock during sleeps. Check every flip time
and RGB565 checksum, each callback's device position, PCM checksum,
ramp and player state, the sleep durations, media names, poll counts,
final device state and all 307,200 final pixels.

The installed intro matched 2,151 flips and 1,737 callbacks. All 30
campaign clips matched, including ANIM10C (387 flips) and ANIM12G
(377 flips) at the early endings. Pressing Escape at the first intro
poll gives five flips. An uneven clock and Escape on poll 37 gives
three flips on ANIM01C. In all, 14,286 flips and 11,965 callbacks in
33 runs. Seven deliberate changes to the initial level, fade duration,
clock origins, side, movie index and stop were rejected. The SDL dummy
driver checks presentation independently. These observations do not
measure hardware latency. See [mission transitions](#mission-transitions)
for the subsequent screen and scheduler.

### Battle card comparison

`check-battle-cards` sends one type 11 record through the original
0x445930 for each of 489 cases. The setup includes a five-slot hand,
a deck straddling index 63, twelve units at radius boundaries, five
buildings including walls on different teams, light, selection and
report state. Both player counts run all 53 card IDs and all 52 Joker
resolutions. Compare the consumed entry, hand, deck, units, buildings,
team counters, orders, effects, messages, music request, palette,
radar and sight grids. The run produced 856 effects and 128 follow-up
orders. All 25 deliberate changes in `scripts/mutants/battle_cards.py`
were detected. This tests the receiving rules without a network.

Run `python3 checks/orders_loop.py build/legion gamedata cards capture dark`
to reproduce three 120-frame scheduler runs from original briefing and
map load. In G2 pick slot zero at (474,21) on frame 5, release at
(270,115) on 12, then try an empty drop on frame 22. Card 21 on frame
31 summons seven units on 32. The other hands cover Domination in G4
and nine summons on B3 frame 21. Compare every frame's pointer, drag
owner, all 64 hand words, four timer rows, outgoing orders, entities,
draw list and pixels. A changed hand owner and a one-pixel cursor error
both failed on frame 5. Changing the encoded card failed on frame 12.

### Missiles, beams and flags

Run `python3 checks/projectile.py build/legion gamedata --special`
for the path through 0x429de0, 0x45b430 and a surviving slot's original
draw pointer. There are 1,094 cases. Vary all 64 missile headings, the
slot 1 coordinate, height, speed, impact boundaries, protection, tick
count, clipping and detail. Beam runs vary the source unit or tower,
age, angle, both display selectors and impact targets. Flags vary the
carrier set, home tile, base ownership and team. Compare the complete
changed records, victory flag, three random states, reports, orders,
channel ownership, draw commands, smoke and the affected cell planes.
All 18 deliberate changes failed, including using the missile's own X
in the descent test, omitting a repeated flash and changing the beam's
origin by one fixed-point unit. The synthetic bank sentinel 75 tests
pointer selection. A separate read after 120 live frames checked the
installed pointer value. The ordinary and `--shots` runs were also
regenerated (1,306 and 1,164 matches).

### Carriers and pickups

`check-carrier` calls the PE through unit +0xc8. The 2,140 cases
compare 100 orders and 38 deliveries along with the unit and building
records, movement grid, clocks, paths and random state. Altering any
of 18 choices in `scripts/mutants/carrier.py` fails the comparison.
`check-power-up` runs `checks/battle_cards.py --pickups` with bit 15
of the case ID selecting the effect path. It compares 590 cases,
112 effects and 85 queued orders. All 20 deliberate changes failed,
including advancing on tick six. The 489 card controls and 25 changed
card builds were rerun for the shared reveal code. See the
[original instructions](memory-map.md#carriers-and-pickups). The
warning-free SDL3 build passed 80 tests in 638.57 seconds. The
separate core build had no SDL or window-system imports.

### Ore and building updates

Run `check-industry` and `check-field-loop` with CTest. The
[building callbacks](memory-map.md#ore-and-building-updates) run in
463 cases, including five reservations, 85 credit changes and ten
removals. Compare the building, command 2, counters, orders, tile
and ore arrays, inverse-map mirror, redraw and draw list.
All 21 changes in `scripts/mutants/industry.py` are detected.

For a full delivery, the second check adds seven placements to a
temporary copy of G1's `Gmaps0.ai`. The installed file is unchanged.
Mine (78,74), refinery (87,74), power (88,68), pad (83,76), carrier
(80,78), truck (82,76) and air transport (85,75) go through the
regular briefing, startup, simulation and display for 1,200 iterations.
The truck takes orders 10, 11, 12, 13 and 14 on frames 2, 114, 224, 304
and 400. A changed mine image, extraction amount or docking timer
first differs at frames 2, 5 and 448 respectively.

### Extended campaign orders

`check-order-alias` runs 304 kept orders through 0x423f70, including
280 destination searches. Vary the actual byte reached by the pixel
arguments, the corresponding occupancy byte and the terrain on the
search path. Compare all 1,744 bytes of the unit. Shifting the
overlay, flame, dependency, selector, macro, radar, owner, text or path-row byte, reversing the clearance test
and changing the final scale are each detected. See
[the address map](memory-map.md#extended-campaign-orders).

`check-campaign-loop` runs from briefing through the natural endings of
G1 at 3,157 and B1 at 3,464. G2 runs to 2,400. The other seven missions
in the default set run to 1,200. The comparison includes the final
iteration even when the run word changes. A premature exit still fails.
Use `python3 checks/campaign_loop.py --extended build/legion gamedata`
for all thirty missions with the same fixed clock and idle input. Add
`B3 B11 B15` to run only those cases. G1 and B1 end as above. B7 ends
at 2,760, B2 at 3,900, G7 at 3,998 and B3 at 4,424. The other 24 run
through 4,800 iterations. Compare scheduler and RNG state every
iteration, all units, buildings and pixels for the first 120 frames,
then every sixteenth frame and on the last iteration. These separate
runs do not establish every route to mission completion.

### Computer bases and team display

`check-computer-base` compares 216 turns through the original 0x447d80.
The 144 base selections and 72 flag placements compare both random
cursors, the six-pass search, team centre, the building and flag
records and the resulting board. Fourteen changes were detected.
`check-player-list` covers 162 combinations and 3,174 drawing commands,
including mode 2, contracts, two resolutions, ranks, names and kills.
Seven changes were detected, including adding one to a single kill
total. The [memory map](memory-map.md#computer-bases-and-team-display)
describes the callers. These checks use local state for additional
teams. Network play remains deferred.

### Fades and radial lights

`check-surface-commands` calls 0x4975f0 with RGB565 masks, supplies
separate palette storage for the two original allocations and calls
0x496140. Compare 219 complete 640 × 480 frames, both scratch arrays
and the mutated point list against `Battlefield::submit`. Include
heights 0, 1, 416 and 480, negative and excessive strengths, clipped
pulses, radii 59 through 181 that read part of the next table, all
16 point weights and repeated writes to one pixel. Eleven deliberate
changes failed. The original out-of-table read first showed up at
radius 59. See [the drawing routines](memory-map.md#fades-and-radial-lights).

### Ground contact and delayed blast damage

`check-overrun` enters 0x454690 in the guest 1,149 times. It compares
three units, the cleared tile, effect, command ring, random cursors and
sound submissions through 0x46f6b0. Cases include all 39 ordinary unit
types in both roles, the map edges, both velocity fields and positions
near the sound listener. The results include 335 crushed units, 167
mines and 131 queued hits. Thirteen changes to motion, range, armour,
concealment, mine effects, damage and sound are detected.

`check-blast-queue` compares 240 calls to 0x45b5a0 and then enters
0x445930 with copies of the newly produced ring entries. It checks
the state at both points, including the random stream, effects and
194 received hits. All eight phases run with last indices −1, 0, 6,
7 and 14. Cases include wrap, a full queue, immediate damage, computer
control and reduced damage. Nine changes to submission, last indices,
attacker fields, scaling, health, receipt and ring capacity are detected.
The B3 mismatch at frame 4,619 is [documented here](memory-map.md#ground-contact-and-delayed-blast-damage).
The normal scheduler now matches B3 through its terminal iteration.

### Computer card selection

`check-computer-cards` runs 1,379 hands at 0x44da70. They cover all
53 IDs and competing targeted cards including 16, 40, 41 and 48.
The comparison includes 665 orders. Ten deliberate changes to targeting,
ties, timers, cash, thresholds, list clearing, slot and next-card
fields are detected. See [the score comparison](memory-map.md#computer-card-selection).

### Map and weapon editor

`check-map-editor` calls 0x4368a0 in the original with the installed
GameText and map 001 layers. Its CRT streams stay in guest memory.
The verifier uses a temporary directory with mixed-case DATA. Compare
227 frames, 9,707 draw commands and 35 complete writes, including
a macro round trip, map save and load, input history at index −1,
ore, the file dialog and all 44 weapon previews. Nineteen mutations
in `scripts/mutants/map_editor.py` each changed the comparison.

`check-mission-step` runs all 122 cases from 0x416fe0 through
0x41c818 with no intermediate stops. S80–S88 clear the selection
count and set 0x716674 to −1. Omitting the editor differs at input
word 17 of S1. Omitting the computer base call changes byte 6 at
0x70db40 in S33. Run `python3 checks/orders_loop.py build/legion
gamedata editor` to drive G1 through Shift+Escape, help, dragging,
tile selection, F4 and X over 120 iterations. 0x418b24 is skipped
while paused so the observer retains the last saved EDI. Only the
editor file writer 0x408440 is suppressed on this path. The direct
probe compares its bytes. See [the editor fields](memory-map.md#map-and-weapon-editor).

### AI sites at the map edge

`check-site-search` starts in 0x448730 (1,744 FPO bytes, 20 argument
bytes) with the team 2 search from B11. Vary y from 122 to 132, the
remembered site, macro height, HUD words and terrain. Of 220 cases
the game accepts 116. Compare the search state and footprint.
All six changes in `scripts/mutants/site_search.py` were detected.
B11 previously stopped at 0x448a61 in frame 3,777 and now matches
through 4,800. See [the search](memory-map.md#updatecomputerplayers-0x447d80).

### Capture keys

`check-screen-capture` enters at 0x41bedf with a controlled frame
and palette. At 0x49c410 it provides memory-backed CRT streams to
the original `fwrite` at 0x49d090 and inline putc. Stop at 0x41c210.
Compare the number, flags, paths, lengths and every byte of 16
files (8,301,656 bytes) over 21 cases. Both shortcuts, simultaneous
use, negative numbers, wrap, a failed BMP open, a patterned row
after the image and two stream addresses are covered. Fifteen
changes to key handling, encoders and memory inputs were detected.

Run `python3 checks/orders_loop.py build/legion gamedata editor`
to compare a G1 BMP made during frame 53 after leaving the editor,
using the same surfaces that the scheduler presented. The guest
writes to memory and the port writes into a temporary directory.
See [the encoders](memory-map.md#capture-keys).

### Gameplay with sound

`check-gameplay-audio` uses the campaign startup with CRT seed 1
and BGM3. Keep the player running across 35 events including card
effects, rejected effects, alarm thresholds and unaffordable orders.
Compare the requested and selected orders, reset byte, both volume
ramps, eight voice starts, levels, pan and source slots. The 71
callbacks include two per event followed by a complete 176,400-byte
ring comparison (6,174,000 bytes). Fourteen changes to the calls at
[these addresses](memory-map.md#gameplay-music-requests) were detected.

`check-play-loop` extends `check-orders-loop` with sound enabled.
The guest opens the loose samples and XM data in memory. Only the
tracker's file calls at 0x489f0c and 0x489f25 use the alternative
seek and read routines at 0x489f52 and 0x489f80. Briefing and
graphics reads still go through the regular loading probe. Use
50 ms per iteration, the stereo 16-bit format, a 44,100 Hz device,
125 ms timer intervals and position floor(n × 44,100 / 8) × 4.
Compare the running player and eight effects channels before each
poll, then the cursors, tick counters and entire mixed ring after
0x4864f7. Video, commands and input are compared in the same run.

The defaults are `groups` (120 G1 frames), `cards` (120 G2) and
`construction` (580 G1), 328 callbacks in total. Eight changes were
detected, including a different construction sound at frame 108
and a different building sound at 373. The other six scripts can
be reproduced with `python3 checks/play_loop.py build/legion
gamedata capture dark messages editor scrolled empty`. They
add 720 frames and 288 callbacks. The device positions are chosen
inputs, independent of any operating system timer.

### Display queue and cursor

Run `python3 checks/display_queue.py build/legion gamedata`.
The guest initializes a 640×480 RGB565 descriptor with 0x4975f0,
supplies distinct single-colour and packed-pair tables, then sends
1,491 commands over 406 submissions. The different tables expose a
choice that is invisible with ordinary expanded colours. The first
mode-4 difference was at (22, 11) on submission 29. A negative box
exposed the second packed colour at submission 118. Commands 15–17
and 19–20 have separate surface and ray probes. Together the checks
cover every low-byte selector, including the unused entries.

The comparison includes the clip height, camera, fog limits, particle
clock, CRT state, both span buffers, the entire 8,192-byte cursor save
area and every primary pixel. At submission 250 a cursor at (−10, −1)
exposed a saved-pixel offset difference at byte 24. At 366 a 5×17
drag box at (0, 0) changed the first span level to 2. The first
failure in the slot dialog with the renderer disconnected was the
fourth flip. All 18 display mutations and both menu disconnections
were detected. See [the dispatch table](memory-map.md#display-command-dispatch).

### Mission transition audio

Run `python3 checks/transition_audio.py build/legion gamedata`.
The guest loads BGM3 at 0x46f810, sets up the mission at 0x414c8b,
starts at 0x41cf32 and advances 741 ms before 0x41d217. A 125 ms
callback uses the byte position of the whole frames played so far.
The real tracker and mixer run through stop, close and unload.
Victory goes through 0x40e480 with 100 ms video samples and Escape
on the sixth. The final mission also plays BGM17 during the four
credit screens with 400 steps of 16 ms and the 3,000 ms fade. Other
cases take the loss and reload branches.

Ten runs cover both sides, all four 8/16-bit mono/stereo formats and
music levels 0, 25, 57 and 128. They match 140 surfaces and 1,593
callbacks. Each compares the delivered PCM checksum, both write
cursors, tick state, both ramps, playing flag, ring checksum and every
ring byte (191,107,350 bytes in total). All ten deliberate changes
were detected, including discarding the step of an unfinished fade.
See [persistent music levels](memory-map.md#music-levels-across-device-changes).

## SDL window events

Run `ctest --test-dir build -R '^check-window-(input|orders)$' --output-on-failure`.
`checks/window_input.s` installs the RGB565 device with the PE routines,
controlled allocation addresses and DirectDraw import and method results.
It calls 0x4052c0 for the messages corresponding to the SDL queue used by
`mission_window.cpp`. SDL uses the dummy video driver and SDL_PushEvent.
The first 298 events cover 99 physical keys, repeats, reversed releases
and an unknown key. A further 49 cover seven mouse positions including
negative and extreme coordinates, buttons and ignored middle clicks.
Checks cover all 256 key words, both coordinate and button pairs,
activation, wait, sleep count and elapsed time, all three queue headers,
device objects and cursor reset. The last 26 events include repeated
focus loss, minimize, inhibited redraw and restore. The two SDL close
signals are tested separately.

The first mismatch before the fix was event 347, zero based. The
original set the input wait to one and dropped the display references.
The SDL host had only changed the active flag. All 18 deliberate changes
in `window_input.py` under `scripts/mutants/` were detected. See
[window dispatch](memory-map.md#window-events-and-display-lifetime).

`checks/window_orders.s` also drives the window procedure between
submissions. It pairs input coordinates with controlled GetCursorPos
results. The port sends those events through the same SDL dispatcher as
the application. Nine scripts cover grouping, deployment, building,
messages, an empty Shift drag, editing, scrolling, cards, capture and
dark terrain. The runs match 1,540 gameplay frames and 2,945 startup
surfaces, with every displayed RGB565 pixel read back from SDL.
Moving x by one first changed pixel (320,240) from 4226 to 16936 on
frame two. Omitting the left button, right button or Control first
changed the comparison on frames 5, 19 and 26 respectively.

## SDL playback

Run `ctest --test-dir build -R '^check-(window|device)-audio$' --output-on-failure`.
`check-window-audio` sends the same [transition sequence](#mission-transition-audio)
through SDL audio streams. Each elapsed interval splits at the 125 ms
timer boundary. The check reads PCM from SDL_GetAudioStreamData,
compares interval checksums over 23,888,400 delivered bytes and checks
every ring byte across 1,593 callbacks and 140 flips. All four changes
in `scripts/mutants/window_audio.py` failed the comparison.

`check-device-audio` opens an SDL dummy playback device through
SDL_OpenAudioDeviceStream. A read-only observer collects the ANIM01C
positions and mixer state under the stream lock while the device
thread requests PCM. The test supplies those byte positions to
0x4864f7 in QEMU, compares the captured intervals, then replays the
positions with the port. All 208 intervals match for PCM checksum,
cursors, tracker ticks, ramps, playing flag and ring checksum. One
run delivered 4,272,128 bytes. The amount depends on the device thread.
Corrupting a byte in the callback changed byte five of the first
timer record. This measures the game at observed SDL positions.
Windows callback scheduling remains unknown.

## Application launch

`check-data-path` exercises `--find-data` with mixed case, invalid
directories, search order and escaped Unicode including a surrogate
pair in `prefs.json`. `window-launch` runs the opening, menus, settings,
slot creation, reload, focus and mission transitions. Installation
entries in the temporary test directory point to the installed assets.
The test creates separate settings and save files. Nine routes repeat
with UseSound zero, including both campaigns. The silent startup omits
two progress flips per load.

With sound on, the original Sleeps hold the screen for 5.9 s between the
intro and the menu and for 5.2 s after a side is chosen. The SDL
application keeps both and pumps window events every 10 ms or less. In
real-time runs with dummy drivers the frame gaps were 6,153 and 5,263 ms
before this change and 6,158 and 5,259 ms after it. Gaps of more than
200 ms between event polls disappeared. The scripted tests do not take
this path. The macOS busy cursor was not observed directly.

The interactive window can take any size. `source/sdl3/screen.hpp` scales
the finished 640×480 frame, keeps its 4:3 shape with black bars and maps
the mouse back to game pixels. The simulation and the compared surfaces
do not depend on the window size. `window-resize` compares every block
center, the bars and five mouse positions at six sizes with SDL's software
renderer. Stretching the picture, dropping the mouse mapping and dropping
its clamp were detected. The scripted mission tests still read back the
unscaled window surface.

## Defeat and retry

Run `python3 checks/launch_loop.py build/legion gamedata`. The
front guest uses `checks/launch_menu.s` with the scripted intro skip,
two clicks and four idle updates. Compare the menu through 0x4515a7
including 27 primary unlocks. Pass 1,056 bytes of state to
a second PE run at 0x4515e9. These contain the CRT state, music offset,
cursor counters, side, mission, slot, route, raw mouse fields and
0x9d5af0 palette. The tests use the supplied campaign data, sound off
and the 50 ms clock. No mission outcome is injected. From the first
load through the retry the PE remains in the same guest. The SDL
executable uses its normal launch, menu, event queue and mission window
with an observer shared by `--verify-diff launch-loop` and
[`--verify-diff switch-slot`](#loading-another-mission-through-options).

At the first menu handoff, `checks/launch_menu.s` also emits the
[network data](data-formats.md#startup-neural-network-tables) and
the terrain word and four single-player setup words. These 426,918 bytes are checked against the running
SDL application and kept out of the second guest's input. Compare
every width, pointer relative to the guest allocations at 0x3c20000,
weight, bias, node and byte of exptab.bin. The first guest leaves
the CRT at 1171099367 with music offset seven.
The [single-player team count](memory-map.md#single-player-setup-before-the-deal)
is two on both paths. With idle input, the direct and menu starts
end G1 at iteration 3,157 and B1 at 3,464. At the last submission 0x6e5a60 is zero, 0x9e2d84
is −1, 0x4b56f8 is 483 and 0x4b95e8 is 123. The guest takes its own
cleanup and retry branch. Compare game time, random states, checksum,
outcome, mission, camera and array bounds at each submission. Compare
all 180 unit rows, team rows, palette and RGB565 pixels on the first
120 iterations, each sixteenth thereafter, the terminal iteration
and all 120 retry frames. The [stale queue](memory-map.md#mission-retry-and-the-first-submission)
first differed at retry frame one. The test rejects an extra or missing
run and a truncated or extended reference.

## Campaign clocks and settings

Run `python3 checks/profile_loop.py build/legion gamedata G1 B15 G4 B2`.
The `profiles` label covers all 30 campaigns. Each invocation edits a
private Siege.ini, keeps sound off and res=0, and runs the PE with
the corresponding [clock inputs](memory-map.md#campaign-clock-and-startup-settings).
`checks/startup_settings.py` reads this file independently. The guest
executes 0x494b98–0x494c05 and 0x494d67–0x494dce, then 0x450de0 up
to 0x450fea. The imports require the two formatted paths, section
and key strings, all thirteen integer defaults and the 256-byte name
capacity. Compare the actual stores, including the initial volume
bytes and the player name through NUL. The port reads the same file
before loading. Direct starts resume at mission entry 0x4515e9 with
this seed and these settings. The [opening test](#startup-through-the-main-menu)
also follows the intervening calls with menu input.

For an index i from 0 (G1) to 29 (B15), take input variant (5 × i)
modulo 8 and row i modulo 6 from the following table. Tick is the
GetTickCount result, and epoch is the time result before the table
random streams are initialized.

| CRT seed | Tick | Epoch | Speed | Detail | Brightness | Depth |
|---|---|---|---:|---:|---:|---:|
| 1 | 123456 | 0x347a1dca | 3 | 1 | 64 | 1 |
| 0 | 0 | 12345678 | 2 | 2 | 68 | 1 |
| 42 | 0x12345678 | 1712272100 | 1 | 3 | 32 | 1 |
| 0xffffffff | 0xffffff78 | 0 | 0 | 1 | 96 | 0 |
| 0x80001234 | 0x40008000 | 0x70000000 | −1 | 2 | 42 | 0 |
| 1171099367 | 0x10001 | 0x55001231 | −2 | 3 | 90 | 0 |

The first row also sets musicvol to 32, soundvol to 96 and the name
to `NoVa 7`. The last row removes musicvol, soundvol, mixrate, mixtype
and name. The executable supplies 64, 128, 22050, 1 and `NuLl`.

Compare all 81,920 text bytes, the clock and random cursors, the
speed, animation and display fields at InitGame return, and the
[ordered input](#campaign-order-matrix) for 240 iterations through
the window procedure. Read back every SDL surface, including startup.
Then launch `--smoke-mission` with the same settings and its usual
idle input for 120 iterations. Both depth settings use the controlled
RGB565 display. Native hardware support is unknown. All six changes
in `scripts/mutants/profile_loop.py` changed the comparison. Swapping
a volume field failed at 0x450ebf with 96 in place of 32. Lowercasing
the name changed the first byte from 78 to 110 at 0x450f8c.

## Alternate campaign and placement

Hold J, I, V and E together at the main menu. Reproduce this with
`python3 checks/launch_loop.py build/legion gamedata --jive`.
The original executes the selector at 0x40db5d. The SDL run posts
four key presses in the same step and four releases before selecting
a side. Each side matches nine menu updates and 32 RGB565 surfaces.
In addition to the [ordinary handoff](#defeat-and-retry), the second
guest receives the language dword at 0x4b9608 and all 1,024 text rows
after the menu has modified them. The CRT state is 1969769998 and
the music offset is seven. Compare the language at every submission.
G1 ends at iteration 3,482 and B1 at 2,465. Both comparisons continue
through 120 frames of the retry. A deliberate change clearing the
language at handoff fails on the first submitted frame.

For direct starts run `python3 checks/jive_orders.py build/legion gamedata G13 G5 G8 B5 G14`.
The `alternate` label covers all 30 missions. The PE loads the
default table and then the alternate table at 0x450cb0. The
comparison checks every text byte before starting the briefing.
Each profile import checks the filename on the PE stack against
the alternate path before returning a field. Compare both difficulty
words, HowToWin and StartCash after setup, then window input,
random streams, state and pixels for 240 iterations. For example,
selecting the default rules changes G5 HowToWin from 3 to 2.
Selecting the default briefing changes pixel (66, 128) on flip 84.
Clearing B5's starting cash changes the low byte from 152 to zero.

### Placement roll matrix

Alternate G13 can enter an endless placement search in the original.
The default comparison checks startup ticks 0x12345678 and 0x12345679
with time fixed to 0x347a1dca. Use the `placement` label for all 16
roll pairs, or append `--roll 4` to a direct G13 check to select the
second table row. The values are total placement attempts compared
at 0x404a1e. The unit number in parentheses marks the search that
repeats. Every other entry continues through 240 gameplay frames.

| ESP+0x28 \ ESP+0xe4 | 1 | 2 | 3 | 4 |
|---|---:|---:|---:|---:|
| 3 | 97 | 225 | 293 (unit 4) | 203 |
| 4 | 97 | 221 | 290 (unit 4) | 129 (unit 1) |
| 5 | 98 | 216 | 287 (unit 4) | 253 |
| 6 | 147 | 212 | 283 (unit 4) | 161 (unit 2) |

`checks/jive_placement.s` records X, Y, AI index, unit ordinal and
type, both rolls, five land bytes and occupancy before each decision.
It replays MOV EDX, EBX and SHL EDX, 7 on return. Each successful
load shows 313 opening surfaces. For a repeating search both sides
stop after 311 surfaces and 129 successive candidates for the same
unit. This includes two full passes and the initial site again. The
verifier checks the 64-position period and rejects any extra bytes.
The optional `SetupOptions::observe_placement` callback is unset in play.
It neither selects sites nor changes the [search in the game](memory-map.md#alternate-g13-placement-cycle).

## Orders with varied settings

`check-profile-orders` exercises two G6 sequences and the G13 east
edge with the clock inputs above. The `profile-orders` label adds
six longer runs.
For example, use `python3 checks/profile_orders.py build/legion gamedata G9-air B4-gap`.
The settings row is zero-based. The variant selects only the input
sequence in `checks/campaign_orders.py`. These comparisons install
the raw key and button states at the dispatch boundary and use the
same sampling interval as `check-campaign-orders`.

| Replay | Variant | Settings row | Profile file | Iterations |
|---|---:|---:|---|---:|
| G6-west | 8 | 3 | Missions.ini | 480 |
| G6-balance | 10 | 5 | Missions.ini | 480 |
| G9-air | 9 | 1 | jivmis.ini | 4,400 |
| G9-air-group | 15 | 1 | jivmis.ini | 4,400 |
| G13-key | 10 | 4 | Missions.ini | 3,600 |
| G13-metal | 20 | 3 | Missions.ini | 120 |
| G14-vent | 19 | 0 | jivmis.ini | 4,224 |
| B4-gap | 66 | 1 | jivmis.ini | 2,480 |
| B4-message | 14 | 1 | jivmis.ini | 2,760 |

The G6, G9, G13-key and B4 replays first stopped at 0x42a6f7 or 0x4241c2. The PE
reads [neighboring fields](memory-map.md#terrain-reads-in-varied-campaigns)
through an offset from the terrain base. The G6-west run also
matched with input through the PE window procedure and SDL. The
diagnostic address recorder in that run left all 641,460,135 bytes
of the original reference unchanged.

For `G13-metal`, frame 26 reaches a [burning figure on the east edge](memory-map.md#burning-figures-at-the-east-edge).
`check-fragments` also sets up 36 separate calls to the object update
loop, one per byte of the metal and flag pointers. The probe varies
the address so that some bytes equal 1, which changes the animation.
Compare the loaded byte and all 1,040 bytes of the updated slot.
`check-map-editor` starts before the sprite loader and compares the
36 zero bytes before the first input. Shifting the terrain index by
one, using the bank index for metal, swapping flag addresses and
setting an unloaded byte to 1 all changed the comparison.

For `G14-vent`, the first [vent table access](memory-map.md#vent-coordinates-after-an-empty-selection)
is on frame 4,113. `check-indoor-orders` also exercises an active
owner and all three weapon buttons for this index. Moving either
coordinate table by one dword changed the result at input 195.

## Orders at the map edge

Run `ctest --test-dir build -R '^check-(group-orders|edge-orders|occupancy)$' --output-on-failure`.
Each test regenerates its reference from the supplied PE. The
[observed address calculations](memory-map.md#orders-and-vehicle-marks-at-the-map-edge)
explain why the map and unit tables alone are insufficient.

- `check-group-orders` enters 0x45f3a0 for 154 inputs. Its first
  100 cases vary both signed fixed-point coordinates in the command
  ring, two group layouts and an open or blocked cell. A separate
  trace at 0x424497 recorded 50 calls from 0x4640a5, all with index
  799 and 25 distinct coordinate pairs. A unit over the click point
  would divert the hit test before this call. The remaining cases
  cover a dead leader, camera centering, the three indoor icons and
  offsets across the left boundary. The comparison includes 592
  outgoing orders and the memory beside the unit and terrain tables.
- `check-edge-orders` uses `checks/window_orders.py` with `blocked
  formation indoor corner fog`. It compares 120 frames per replay
  through the original window procedure and SDL dummy driver.
  The B3 group order on frame 35, G13 radar order on frame 59,
  G11 Shift release on frame 95, and the two right-edge scrolls
  cover 2,229 surface readbacks including startup. The old renderer
  first stopped at frame 5 in G13 and frame 37 in B12. Altering
  either source of light beyond the grid changed pixel (622, 0)
  on frame 5 or 12 of the corner replay.
- `check-occupancy` enters 0x451b00 with unit 1, type 12 and its
  callback at 0x452f10. It varies the width flag, altitude and
  existing marks on both edges for each Y coordinate. Compare the
  full unit, both grids and the adjacent 128 bytes on each side of
  the ground grid in 1,280 calls. Deliberately dropping either side
  write, replacing an occupied byte or marking aircraft on the
  ground each breaks the comparison.

## Shots and indoor selection

Run `ctest --test-dir build -R '^check-(stray-shots|indoor-orders|indoor-window|indoor-scroll)$' --output-on-failure`.
The [projectile reads](memory-map.md#missed-shots-west-of-the-map) and
[selection offsets](memory-map.md#indoor-panel-indices-and-missing-group-members)
give the corresponding storage.

- `check-stray-shots` calls the PE at 0x42a140. For 101 byte addresses,
  `checks/projectile.py --edges` puts a wall on the negative column
  used by the shot. The PE and port vary six patterns with two types,
  2 and 18. The 1,212 comparisons include 168 outgoing orders. Setting
  the padding byte to 4 or dropping a live byte changes the first
  random state comparison. All 18 changes in
  `scripts/mutants/stray_shots.py` were detected. Clearing the entire
  sent message and clearing just byte eight fail at cases 133 and 229
  respectively. The corresponding bytes in idle play can be zero. Separate G6 mission
  traces matched through 825, 530 and 160 iterations respectively.
- `check-indoor-orders` enters 0x45f3a0 with the follow index left by
  an empty Shift drag. The 216 inputs for 18 adjacent records vary
  owner, activity and all three weapon buttons. The ranges in
  `checks/indoor_fields.inc` and two existing map grids cover the
  writes. Each record spans 0x98 bytes, including index 2188 where
  0x70 bytes in the vent X table precede 0x28 in Y. Twelve more inputs enter mode 3 at 0x4626b0
  with primary −1. They vary the old type and the contents of the
  group, including a count of one with a missing first member.
  The eleven deliberate changes in `scripts/mutants/indoor_orders.py`
  each caused a difference. A G15 mission trace matched through
  3,460 frames including the loss of unit 6 at frame 3,415.
- `check-indoor-window` replays 13 scripts from `checks/orders_loop.py`
  through the PE message handler and SDL dummy window. These cover
  1,560 mission frames and 5,821 readbacks including startup. Run an
  individual script with `python3 checks/window_orders.py build/legion gamedata NAME`.
- `check-indoor-scroll` scrolls the camera with the mouse and arrow
  keys before a short Shift drag. The last five rows below cover
  another 600 mission frames and 2,229 SDL readbacks. Forcing both
  selection tests to succeed adds three commands on frame 82, 34,
  37, 52 or 100 respectively. All five changes in
  `scripts/mutants/indoor_scroll.py` failed on the expected frame.

| Mission | Replay names | Observed indices or action |
|---|---|---|
| G5 | `work`, `generator` | 1232, 528 |
| G8 | `display` | 2480 |
| B10 | `sent`, `packet`, `counters` | 1808, 2064, 1552 |
| G14 | `queue`, `reloc`, `beyond`, `gap` | 2384, 2608, 3824, 1872 |
| B5 | `resource`, `text` | 2576, 1168 |
| B7 | `cleared` | Release a card in mode 3 with no selected unit |
| G14 | `mapcy` | 240 at camera (5, 24) |
| B5 | `effect` | 912 at (31, 9) |
| B5 | `dependency` | 1104 at (37, 11) |
| B10 | `allocation` | 2128 at (68, 12) |
| G5 | `description` | 2160 at (54, 19) |

The `beyond` script reserves zeroed memory up to 0xd50000 before
staging game files. This keeps the input files out of the tested
address range. This script checks the QEMU layout only.

## Victory through player input

Run `python3 checks/victory_loop.py build/legion gamedata 2 0`.
`check-victory-loop` uses button 2. `check-victory-audio` uses button 0
with the mixer running. Both start at B10, map 36, with the usual
mission fixture (seed 42, a submission every 50 ms). Mouse input goes
through the PE window procedure at 0x4052c0 and the SDL event queue.
The game calculates the outcome, timer and next mission itself.

Drag from (136, 53) to (500, 230), release on frame 7 and press the
weapon button on frame 12. On the radar, click the following tiles
on frames 20, 452, 777, 1032, 1352, 1652, 1932 and 2222. The soldiers
have time to fire while stopped between orders.

```text
(42,27)  (60,27)  (79,35)  (85,53)  (85,77)  (100,89)  (106,102)  (121,102)
```

| Button | Result becomes 1 | First sound request | Notice queued | Last B10 submission | SDL surfaces through B11, silent |
|---|---:|---:|---:|---:|---:|
| 2 | 2333 | 2334 | 2413 | 2493 | 3377 |
| 0 | 2340 | 2341 | 2420 | 2500 | 3384 |

Both routes play the opening of ANIM11C, supply Escape at 600 ms and
continue through B11, map 30, with 120 frames of group orders. Compare
the outcome, end timer, mission number, commands, selection, maps, RNG
and primary pixels on every frame. Read back each SDL surface with
the dummy driver, including the briefing, loading and movie. The full
unit, building and AI snapshots follow the ordinary 120-frame and
sixteen-frame sampling rule. See [the trigger and timer](memory-map.md#arrival-and-victory-in-b10).

All four changes in `scripts/mutants/victory_loop.py` failed on the
button 2 route. Excluding the left edge missed the result on frame
2333. Delaying the notice reduced the command count from 64 to 34 on
frame 2413. A double increment gave mission 12 on frame 2493. Choosing
the wrong clip changed pixel (0, 0) of flip 2876.

### Sound from victory to the next mission

Run `python3 checks/victory_audio.py build/legion gamedata`.
The requested 44000 Hz type 3 device supplies 44100 Hz stereo 16-bit
samples. Use 125 ms timer intervals across gameplay, sleeps and movie
playback. Restart the device position at each open. Compare the XM
state, sample sources and eight 80-byte effect records before each
50 ms advance. At 0x4864f7 compare the delivered audio checksum, write
positions, levels and tick state, then every byte of the mixing ring.
The checks use the SDL dummy device with controlled consumption.

| Button | SDL surfaces | Callbacks | Played bytes | Ring bytes |
|---|---:|---:|---:|---:|
| 0 | 3388 | 1087 | 23,968,348 | 191,746,800 |
| 2 | 3381 | 1084 | 23,902,196 | 191,217,600 |

Both variants matched. The first visible state difference during
development was the pan of effect 0 on frame 1 of B11, 64 in the PE
and zero in the port. Comparing the other fields also exposed a master
of 64 on the first B10 frame where the PE still held zero. Four changes
in `scripts/mutants/victory_audio.py` failed on the initial master,
the cue on frame 2341 or the state carried through the movie.

### Effects across an unload

`check-effect-lifetime` calls 0x451418 through its 500 ms wait, then
0x40d5cb for the menu samples. Start Opclick.wav with 0x46f780 on
channel 3 (array index 2), at 4000 Hz with level 27 and pan 9. After
125 ms, close via 0x46fbc0 and unload via 0x46f580. Start the menu
again and let the sound finish. Compare seven sets of eight channel
records, 49 callbacks and 1,080,448 played bytes. Clearing the active
mask, resetting the cursor, dropping the retained state and modifying
the retained PCM all caused differences. The latter two changed the
ring on the next device's first callback. See [channel lifetime](memory-map.md#effect-channels-across-device-changes)
for the guest allocation rule.

## Effects before the first timer

`check-next-audio` runs G8, B2, B4 and B12 with sound and ordinary group
orders through SDL. After 51 frames the probe supplies the victory flag
and timer 480. The original step handles the last notice tick, the
victory cue, intermission and change of mission. Compare all 52 frames
on the first map and the first 120 on the next, including the effect
records, tracker and every byte in each callback's output ring. For
a win reached entirely by player orders use [B10](#victory-through-player-input).

To reproduce every pair, configure with `-DLEGION_TRANSITION_TESTS=ON`
and run `ctest --test-dir build -L transitions --output-on-failure`.
All 28 pairs matched with sound and all 28 matched with sound off.
Initially six pairs differed at the very first timer on the opening
map. For G8 the original ring checksum was 1459730393 and the port
gave 2737162209. Removing the reserved slots from the first pass
reproduced that difference. Forcing every start tick to be positive
and muting the reserved slots also failed the comparison.

`check-early-effect` returns from the original menu setup at 0x4514a6
before the wait and reopens at 0x46f5d0. It plays the click and the
slow sample from [the unload check](#effects-across-an-unload) at tick
zero. Set the music target to 120 with a step of one, advance 125 ms,
click again and advance 875 ms. Compare all eight channel records at
five points per format, the device position, played checksum, both
cursors, tracker, both ramps and every ring byte on each timer.

| Mode | Output | Played bytes | Callbacks |
|---|---|---:|---:|
| 0 | 11,025 Hz mono 8-bit | 11,025 | 8 |
| 1 | 22,050 Hz stereo 8-bit | 44,100 | 8 |
| 2 | 22,050 Hz mono 16-bit | 44,100 | 8 |
| 3 | 44,100 Hz stereo 16-bit | 176,400 | 8 |

All four matched. Skipping the reserved records in either mixer,
selecting the wrong volume ramp and keeping tick zero on a later
click each failed. See [tick selection](memory-map.md#effects-on-tick-zero).

## Shift-drag after a selection

Run `ctest --test-dir build -R 'check-(building|panel)-drag' --output-on-failure`.
Each comparison uses the original window procedure and the SDL dummy
driver for 120 frames. Hold Shift, press the left button over an empty
area, extend the rectangle by 44 × 37 pixels and release before letting
go of Shift. In the enemy cases first type `vscandle` in chat to reveal
the map. The complete event rows are in `checks/orders_loop.py`.

| Scenario | Mission | Release frame | Dword read at 0x460f10 |
|---|---|---:|---:|
| `hq-clipped` | B2 | 14 | 0x000005b0 |
| `hq-visible` | B2 | 21 | 0 |
| `health` | B2 | 14 | 0x003f0053 |
| `power` | B2 | 21 | 0x00862167 |
| `primary-wall` | G12 | 14 | 0x00010140 |
| `enemy-wall` | G12 | 66 | 0x00430f8c |
| `enemy-power` | G6 | 46 | 0x00000380 |
| `pinned` | B2 | 27 | 0x0000070d |
| `pinned-empty` | B2 | 47 | 0x00000082 |
| `lost-unit` | G4 | 26 | 0x000001b8 |

For `lost-unit` select just unit 0 and drop Domination from the third
slot onto it. On frame 19 the primary and first member are both −1
and the count remains one. The empty release restores 440 and zero.
The pinned cases compare the panel's saved selection as well as the
player's live one. Scrolling 16 cells south before dragging leaves
different Y coordinates for the last two sort candidates. Reversing
those candidates changed the low byte on frame 27 from 13 to 144.
All seven deliberate changes in `scripts/mutants/building_drag.py` and
all four in `scripts/mutants/panel_drag.py` caused a difference.
See [the stack writers](memory-map.md#selection-backups-by-caller).

## Campaign order matrix

`checks/campaign_orders.py` starts from the ordinary mission briefing.
The first number after the mission selects one of eight deterministic
sequences. The optional second number limits the run. For example,
`python3 checks/campaign_orders.py build/legion gamedata G12:7:1950`
covers the empty enemy-wall drag on frame 1930. Only the input generator
uses the variant's seed. The PE and port use the same campaign random
streams, clock and 12-byte input rows. Variant 0 starts with an existing
short replay, including the G1 construction, G2 cards and G4 capture
routes. Other variants begin with five idle frames.

The regular `check-campaign-orders` test runs G6:7 through frame 160
and B7:4 through frame 560. To include the full set, use a separate
build directory so the quick suite keeps its usual tests.

```sh
cmake -S . -B build/long -DLEGION_LONG_ORDER_TESTS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/long --parallel
ctest --test-dir build/long -L long-orders --output-on-failure -j 3
ctest --test-dir build/long -L sound-orders --output-on-failure -j 2
ctest --test-dir build/long -L save-orders --output-on-failure -j 2
ctest --test-dir build/long -L switch-slots --output-on-failure -j 2
```

`long-orders` includes 240 runs, eight per mission. The guest emits
a final snapshot on the submission that clears 0x6e5a60 or after
4,800 iterations. `FrameCheck` advances through that submission
and checks both the run word and the end of the trace. No list
of expected end frames is fed to either side. Check the scheduler,
random cursors, commands, selection, card and input state every frame.
Compare all units and buildings, the first 32 AI nodes, the AI teams,
adjacent palette and every pixel for the first 120, every sixteenth
frame thereafter and the final frame. The following pairs initially
differed on the primary selection. Each matched to its end after tracing
[the five stack slots](memory-map.md#selection-backups-by-caller).

| Mission and variant | First differing frame | Action before the empty Shift drag |
|---|---:|---|
| B2:2 | 1441 | Select HQ 0 |
| G6:6 | 3435 | Select enemy power plant 4 |
| G12:3 | 1443 | Select primary wall 290 |
| G12:7 | 1930 | Select enemy wall 234 |
| G15:6 | 3556 | Lose the only member of the group to Domination |

`sound-orders` runs variant 0 with audio for each mission. To select
other variants use `python3 checks/campaign_audio.py build/legion
gamedata B2:2 G15:6`. This adds [the mixer and device cursor
comparison](#gameplay-with-sound), including every output ring byte.
Large runs can use more than 3 GiB of temporary space per worker.

`save-orders` runs variant 0 of each mission through [save, restore and
fresh startup](#save-and-reload-after-orders). `switch-slots` uses the
same inputs to make destinations for [the G1 options dialog](#loading-another-mission-through-options).

## One guest from opening to mission

Run `ctest --test-dir build -R '^check-boot-(loop|audio)$' --output-on-failure`.
The original runs 0x494b98, 0x494d67 and 0x450de0. Click (320,182),
then (103,210) for G1 or (537,210) for B1. At 0x4515e9 the probe
saves registers, selects the mission clock and profile adapters and
records the menu handoff. Resume the displaced `mov esi,1` and the
call at 0x4515ee with the same heap, globals and stack. This made
the [initial team count](memory-map.md#single-player-setup-before-the-deal)
and [graphics allocation order](memory-map.md#graphics-allocations-through-the-menu)
observable through the normal application.

The comparison covers the 1,056-byte handoff, network and setup data,
allocation tables at handoff and 0x451650, and 120 submissions at
0x41d209. It checks actions, units, buildings, objects, checksums,
random state and displays. The SDL dummy drivers returned 340 G1
and 404 B1 startup surfaces with sound off. Sound added two surfaces
on each side. The live allocation table also participates in
`check-switch-slot`, including the second menu close.

`checks/boot_audio.s` stages effects at 0x06000000 and mission files
at 0x0a200000. 0x4864f7 runs on a 125 ms timer. The opening advances
the sound state before mission observations begin. The script injects
no callback between campaign selection and completion of mission
loading. Compare logical voices and requests each frame. Check
position, levels, ticks, full ring and the hash of the SDL output at
each complete interval. Each side matched 48 callbacks and 1,058,400
PCM bytes over 120 steps of 50 ms. Resetting the timer, losing the
voices, changing the first request and changing the loading volume
target each failed the comparison.

## Saving and resuming in one guest

`check-resume-loop` follows the same opening on both sides with sound
off and on. Escape after 20 submitted frames. Select Save at (320,190),
choose row three at (135,245), type A and press Return. Open sound
at (320,163), choose 22,050 Hz at (45,164), close at (320,447) and
resume at (320,137). The 17 input samples in `checks/resume_loop.py`
are supplied to the PE menu and as events to the SDL application.

Compare every primary unlock in the dialog while 0x4af818 is one.
All four routes compare 40 dialog surfaces and the 120 mission
surfaces, including the [mission cursor](memory-map.md#cursor-at-the-first-options-flip).
0x4321f0 writes to isolated streams for the temporary image at
0x0c000000 and the slot at 0x0c400000. The temporary read and delete
also go through adapters. Compare the whole slot, 341,737 bytes for
G1 and 341,354 for B1. The application uses a disposable save
directory. The test rejects changes to its staged input files.

0x40dce0 (FPO 1,264 bytes, no arguments) reaches 0x46f5d0 on the
click at 0x40dfa7 and again on exit at 0x40e175. 0x40e163 calls
0x451790 (576 bytes, no arguments). Check both sets of ten profile
writes, the device rate, stride and buffer length. With sound on,
each route matched two reopens, 102 timer callbacks and 1,620,672
PCM bytes ending on complete intervals. A partial interval before a
device close has no corresponding timer event and is excluded. The
SDL observers are active only during comparisons.

The four deliberate changes in `scripts/mutants/resume_loop.py` failed
on the first dialog pixel under the cursor, slot byte zero, the profile
length and the device position at timer 46. The last change drops the
second open when leaving the dialog. Reusing the output buffer inside
a second open was indistinguishable in this sequence.

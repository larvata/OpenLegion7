# G11 from mission selection to the live loop

The smallest installed start I found with one unit callback pair and no
buildings is **G mission 11**. The pinned [executable](target-manifest.md)
completed 120 ordinary scheduler iterations in QEMU with the briefing,
loading, simulation, render queue, software cursor and display enabled.
The observations below are from that executable. The subsequent [continuous comparison](qemu-probe.md#continuous-mission-comparison)
uses a fresh PE run and the same mission runtime as the SDL window. It
extends this initial survey to 1,200 iterations.

## Reproducing the original

1. Use the installed `[GMission 11]` in `DATA/Missions.ini`, with side
   zero, one human, campaign mode 0, fresh load (0x4b5658 = 0), save slot
   −1 and no input. Map 39 has terrain 3, difficulty 9, four identical
   starts (10,13), one AI, tech 0 and win condition 3. Starting cash,
   extra cash and the AI cheat count are zero. `PVStart` gives three
   units of type 20. `PAStart` is empty. `DATA/Gmaps39.ai` supplies
   eleven more. Resolve file names case-insensitively.
2. Use the local settings for detail 3, resolution 0, depth 1, map
   animation 1, speed 1, hardness 1, brightness 68, both volumes 64
   and name `NuLl`. The survey explicitly disabled sound (0x4d85a0 = 0).
   Leave 0x4aebe0 zero and call 0x40b8d0 as at 0x45128c. This sets
   0x4e7350 and 0x803c40 to one, 0x507358 and 0x834f88 to two.
   Set 0x4aee00 to 1, 0x5474ac to 8 and 0x8574f8 to 11. The initial
   difficulty 7 at 0x507484 is overwritten with **9** at 0x402c53
   and again at 0x4034bd. This affects 0x467d80 and 0x415e17.
3. Use the mapped image and import adapters described in
   [the probe notes](qemu-probe.md). Load GameText at 0x450cb0.
   Construct the RGB565 renderer via 0x495d70 with a 0x4000-byte
   scratch area and masks 0xf800, 0x07e0, 0x001f. It allocates the
   0x3a78-byte object and calls 0x4975f0. Keep its 0x2000-byte palette
   and 0x40000-byte pair table alive. Start with a locked 640×480
   back buffer. Return the same back storage on subsequent locks
   and a distinct primary buffer. Use the full-brightness WS1 lookup
   from 0x478d30. Use separate GlobalAlloc blocks
   beginning at 0x02400000 as in [the continuous launch](memory-map.md#graphics-allocations-through-the-menu).
   The addresses are choices of the reference adapter.
4. Set the raw and polled cursor to (320,240), zero adjustment and
   buttons, no keys, active window, empty PeekMessageA. Seed CRT
   0x49c530 with 42 before the mission. GetTickCount returns 0x12345678,
   CRT time returns 0x347a1dca and writes it through a non-null argument.
   The local SYSTEMTIME words are 1997, 10, 3, 1, 12, 34, 56, 789.
   Start the millisecond clock at zero, add each Sleep duration and
   advance 50 ms on timeGetTime returning to 0x40ea7a, 0x40f13e or
   0x41d0cd. Other reads return the current clock. The clock script
   deliberately gives one full step per iteration.
5. Enter at 0x4515e9, after mission selection. 0x4515ee clears prior
   graphics and 0x4515f5 sets the asset pass to 1. 0x451646 calls
   0x40f2d0. Run its initial clears (including 0x435580 and 0x446450),
   0x402ae0(11) at 0x40f4f7, 0x40e820 at 0x40f4ff, the entire visible
   load from 0x40f504 and 0x403350 at 0x416908. Supply both LA and LB
   WS1 streams, NEWFONT and LEGLOG BIM and COL, all seven MAP layers,
   AI, rule, offset and graphics files. Keep the open WS1 stream
   independent from the graphics streams. Allow the PE to run its own
   decoder, input polling, placement and cleanup.
6. Observe 0x451650 on the AX-zero path, then 0x41d209 after each
   submission. In the survey an observer saved the registers at each
   site, copied state to the host and replayed the displaced
   `mov %edi,0x4b564c` or `cmpw $1,0x6e5a60` before continuing.
   0x451656 calls 0x41cd90. The simulation, updates, input handlers,
   fog animation and display routines ran in the PE. No stop sites
   from the isolated loading or scheduler checks may remain active.

The comparison point at 0x451650 had 313 primary unlocks, 8186 polls,
history index 16, call index 1 and loading counter 70. A separate
survey beginning at the post-briefing boundary produced the same
120 per-frame RNG states, state checksums, command counts and primary
hashes. It had 237 fewer unlocks, 1530 fewer polls, a 6684 ms earlier
clock and four fewer history entries. It also allocated banks at
different addresses.

## State to carry across startup

Verified at 0x451650. The camera is (0,6), origin (0,0), view 20×13.
The inclusive slot ceilings are 178 at 0x6e5b38, 798 at 0x83a402 and
−1 at 0x804310. Count occupied rows separately. At 0x67fe10 with
stride 0x6d0, rows 0–2 belong to team 1 and rows 3–13 to team 92.
All have words +0x02 = 20, +0x0c = 1, +0x62 = 0, +0x6e = 1,
+0x656 = 0 and dwords +0xc8 = 0x457610, +0xcc = 0x428f70. The team
92 rows have +0x04 = 1. No row at 0x805df0 with stride 0xe0 has both
dwords +0 and +8 nonzero. A separate roster survey using the startup
fixture also found G8, G14, B5 and B10 with this pair, more units and
no active buildings.

| State | Value at startup return |
|---|---|
| 0x834f84, 0x90a27c, 0x9d49c0, 0x4d97f0 | 0x442, 131, 66, 26255348 |
| 0x4afbe0, 0x6df0f8, 0x507478, 0x80315e | 3, 1, 1, 1 |
| 0x668ccc, 0x75ba10, 0x803c40, 0x834f88 | 1, 1, 1, 2 |
| 0x4aea54, 0x4aea50, 0x4b95e8, 0x835034 | 1, 0, 0x141, −1 |
| 0x66cd60, 0x6cc850, 0x71b5f8, 0x71a08c | 0, 2, 1, 1 |
| 0x4ad440, 0x4af900, 0x4d858c, 0x909500 | −1, 999, 15, 0x863920 |
| 0x4c1dd4, 0x4c1dd8, 0x67fdbc, 0x716674, 0x66d418 | all −1 |
| 0x834f90, 0x834fb0, 0x6e5a60, 0x66d3a0 | all 0 |
| 0x4d8a30, 0x4d8a34, 0x4d8a38 | 0, 0, 10000 from PE data |

The briefing leaves NEWFONT.COL allocated. 0x40f27e–0x40f2c1
releases the font BIM and crest BIM and COL. The three intervening
addresses point at static palettes. For a matching separate block
0x408070 subtracts its size **twice**, at 0x4080c2 and 0x4080e7.
Only freeing the last entry decrements 0x4aebdc. Thus slots 0 and 2
are clear and slot 1 holds 0x02405786. At 0x451650 there are 155
slots with 153 live blocks. The accounting total is 8,308,202 and the
next address is 0x02c90c02. These slot numbers depend on the load history.

| Consumer | Global | Survey slot in 0xa06fe0 |
|---|---|---|
| Mission palette, tiles | 0x66cd44, 0x859520 | 3, 6 |
| Troop banks and shadow | 0x85304c, 0x83a4b8, 0x8574f0 | 7, 8, 9 |
| Panel, cards, fog, radar frame | 0x719fa0, 0x6724a4, 0x763370, 0x7166a8 | 10, 12, 13, 18 |
| Digits, cursor, power, ID | 0x66d904, 0x83a4c0, 0x7f7e20, 0x83a340 | 22, 30, 44, 51 |
| Door, fan | 0x70e360 slots 8, 10 | 153, 154 |

## Loop entry and step wiring

Verified instruction path. Use `python3 scripts/fpo_functions.py --csv`
for bounds. 0x40f2d0, 0x41cd90, 0x416fe0 and 0x428f70 lack FPO
start records. The latter two take one stack argument, respectively
the draw flag and the unit index. The FPO lengths and parameter
sizes for the additional routines are in bytes.

| VA | Length / parameters | Role |
|---|---|---|
| 0x402ae0, 0x403350 | 2160 / 4, 6640 / 4 | Campaign map and setup |
| 0x457610, 0x456e80 | 16 / 4, 1312 / 4 | Type 20 update and movement state |
| 0x454d20, 0x454690 | 8256 / 4, 1264 / 4 | Ground orders and preliminary state |
| 0x45f3a0, 0x465540, 0x460680 | 2320 / 0, 1008 / 0, 4304 / 0 | Local player, key checks and mode 0 |
| 0x492c00, 0x493f20 | 208 / 0, 320 / 0 | Submission and flip |
| 0x496140, 0x495f00 | 1696 / 8, 320 / 0 | Command dispatch and particle update |
| 0x4967e0, 0x496950 | 368 / 16, 464 / 8 | Terrain and fog |
| 0x4975f0, 0x49a130 | 656 / 16, 800 / 16 | Renderer constructor and cursor |

At 0x41cdd0 push the 0x4b80d4 call label into the existing call
ring. Set 0x9d6b54 to 1. Clear the dwords at 0x9d5ae0, 0x4d8580,
0x90a274, 0x92ab54, 0x773400, 0x7ffee0, 0x90aaf0, 0x9dbbf0,
0x90a270, 0x92ab20 and 0x4af818, eight dwords each at 0x719fb0
and 0x859560, sixteen at 0x9d6b90 and the counter at 0x8564ec.
After the RET at 0x494a00 set word 0x83a3f2 to 1, clear dwords
0x7533c8 and 0x70db30 and word 0x66cda2. Call 0x4011a0 and twice
0x494900 (Sleep 16 then 0x450bf0). Clear dwords 0x9e2d84, 0x994978,
0x753414, 0x4af7a4 and 0x6df3b0, and word 0x9de400.

The new mission and sound-off gates lead to 0x41cfb6. Clear words
0x8464ec and 0x4af6cc and dword 0x7733f8. Write 1 to the run word.
0x41d071 sets the baseline, 0x401000 samples GetTickCount, and
0x49c690 receives the address 0x92ab50. Set 0x8564ec to 1 and
0x4b5700 to 0. 0x492b70 selects queues A, B, C at 0xa580c0,
0xa660c8, 0xa740d0 and clears counts, preserving status words.

Recommended wiring in the portable core, inferred from the matching
source boundaries and [scheduler](memory-map.md#mission-loop-and-window-dispatch).

* Preserve the `CampaignState` CRT state from `prepare_mission`, both
  table cursors and the same unit, building, object, grid and command
  storage through `finish_initialization`. Use the map difficulty for
  `MissionSettings`. Keep variant 0x66cd60 separate from tile mode
  0x6cc850. Copy the mission number to `ChecksumGlobals`. Its five
  additional arrays were zero here. Bind `ObjectWorld::calls` to the
  active loop, carry over both log rings and bind each graphic address
  to its allocation, including separate blocks and overlays.
* Share the cursor and activation state, input history, ESC key,
  0x716632, run word, player count, pause flag, clock and volume ramp
  between startup, scheduler and step. A default-zero 0x4aea54 enters
  the inactive-window wait at 0x417076.
* Bind a `StepContext` to the current one of three persistent queues
  after the scheduler swaps current and next. Reset only the count.
  Call `begin_step`, `economy_pass`, `alert_pass`, `input_pass`,
  `message_pass`, `scroll_map`, `radar_pass`, `objective_pass`,
  `update_pass`, `draw_pass(context, draw)`, `panel_pass` and
  `local_player_pass` in order. The last includes the step tail.
  Keep the queue count in its frame header. The separate dword
  0xa82100 was zero at every end-of-frame observation.

## Callbacks reached on idle frames

Verified for this route only. The offsets below refer to the unit row.

* 0x457610 calls 0x456e80, which first calls 0x454d20 and then,
  inside it, 0x454690. 0x4546e3 clears +0x8c. With +0x652 zero,
  0x4548df clears +0x654. The rule word at 0x4c0858 + 76 × type
  + 0x1c is zero on both tests. The ground routine has no active
  target, order +0x62 is zero and +0x68 clears. For team ≤ player
  count, 0x454fd5 and 0x45501a compare twice the team distance
  against the unit's distance in cells using 0x429cd0. The team index
  is masked by 7. Order 0 branches through 0x456d34 to 0x4550c8.
  State +0x6e = 1 takes 0x455103, which clears word +0x70 and dwords
  +0x2c and +0x30, and sets word +0x8c to 1.
* With signed +0x50 shifted right 16 equal to +0x54, 0x455482
  increments word +0xaa by dt. When it reaches 130 + 4 × (slot & 15),
  reset it and alternate +0x54 between (+0x34 >> 16) plus and minus
  8, masked by 63, using +0xa8. This starts at frame 44. On the
  unequal path 0x4553f7 resets 0x6dd174 and stores positive dt there.
  Each tick forms the signed difference wrapped into [−32,31].
  Add 0x8000 to +0x50 for a negative difference, subtract it for a
  positive difference or snap to +0x54 shifted left 16 on equality.
  Mask by 0x3ff000 after each iteration.
* Rule +0x16 enables the scan. With +0xa0 = −1, 0x455631 checks
  (frame & 7) == (slot & 7). 0x455672 walks through 0x6e5b38
  inclusively, checking self, team, life, special ownership, type,
  +0x6cc and visibility at 0x66da10 + 128 × x + y. The flag 0x800
  at +0x688 affects team and vision checks. No candidate takes the
  close-target path after the pixel distance call at 0x455795.
* Back at 0x456e9c, +0x34 takes word +0x44 shifted left 16. HP
  exceeds 256, velocity is zero, orders 5 and 6 are absent and
  +0x670 is zero. 0x457152 sets +0x656 to 99 and +0x65a to 0.
  Type 20 has neither order 2 nor 3, returning at 0x457391.
* 0x428f70 uses the bank at 0x85304c, or 0x83a4b8 for +4 equal
  to 1. Screen coordinates subtract camera × 32 from signed fixed
  positions shifted right 16, wrapping as words. Cull x outside
  [−176,(width+6)×32) or y outside [−131,(height+5)×32). Add the
  origin and subtract signed halves of 0x4c0e4e and 0x4c0e50
  truncated towards zero. Set +0x65c and store x, y, width, height
  at +0x65e through +0x664. The +0x656 = 99 branch at 0x4290fb
  uses frame `120 + 2 * ((((direction + 1) >> 1) - 8) & 31)`
  with direction from +0x50 >> 16. 0x493790 queues the shadow from
  0x8574f0 before 0x426600 queues the unit. The first three pairs
  use x = 120, 184, 248, y = 79 then 78 and frame 168.
* 0x45f3a0 has 0x8564e0 zero, 0x4c1db8 nonpositive, 0x4c1db4
  unequal to 1 and 0x78bd70 = −1. Copy word 0x75ba10 to 0x668ccc
  and clear 0x6682d6 and 0x4c1db0. All seven type tests using
  0x4aa268 and 0x834a80 are clear. With 0x716674 negative,
  0x45fb6c sets words 0x4e1088, 0x4e1224, 0x4e0d40, 0x4e1650
  and 0x4e15e4 to −1 and clears 0x4e1228 and 0x4e10dc. The
  0x465540 call clears 0x4e0f58, 0x4e0d3c and 0x4e1654. Clear
  0x6dd230 and dispatch mode 0 at 0x45fc2b to 0x460680. The
  no-key, no-button path sets dwords 0x4c1dd4 and 0x4c1dd8 to −1
  at 0x46089c and 0x4608a2.

## Submission affects the random sequence

Verified. Each ordinary iteration ends with ten scheduler polls,
0x495bb0, 0x41c860, the 0x4b8020 history entry, 0x492c00 and
the clear of 0x4b570c. Submission writes 1 to 0x4d7de0 and the
device gate reads 0x4d7db4. At the first three returns the
current/display/next pointers are C/A/B, B/C/A and A/B/C. The
first submission uses the empty queue A. The next displays the
commands generated on frame 1. The active cursor is drawn even
on that first empty submission.

The Lock call at 0x492c7f uses vtable +0x64, size 108 and flags 1.
It takes pixels from descriptor +36 and calls 0x496140 on the
display queue. 0x493f20 unlocks the back surface and locks the
primary. 0x493f90 calls 0x4960f0 and 0x49a130 for the software
cursor. Both shift dwords are zero, so 0x494028 copies 76800
eight-byte groups. After primary unlock, clear 0x4d7dc0 and then
the display header. Loading's enclosing 0x494060 also polls the
cursor and relocks the back surface. Those extra actions do not
occur here.

0x496194 dispatches the low byte at +24 of each 28-byte record
through 0x496770 and 0x496718. Commands reached on this route follow.

| Kind | Observed effect |
|---|---|
| 1, 4, 9, 12 | 0x499c50 with mode 8, 7, 8, 8 respectively, then 0x499440 |
| 3 | Bounds and color checks at 0x4961e4, palette pixel at stride 640 |
| 5 | 0x4967e0 records camera and draws 20×13 tiles using 0x49a4e0 and 0x49a450 |
| 6 | Advance the particle clock, then 0x496950 with fog bank and 0x672d80 |
| 8 | 0x499440 for each radar row, 128×128 at (4,4) on frame 1 |
| 10 | 0x498500 with the color from the pair table |
| 11, 13 | Set renderer height and local sprite argument from signed word +10 |
| 18 | Set dwords 0x4d8a28 and 0x4d8a2c from signed words +8 and +10 |

At 0x4962cf command 6 adds two to 0x4d8a34. If the old signed
0x4d8a38 is greater, reset count 0x4d8a30 and copy the new clock to
0x4d8a38. Otherwise call 0x495f00 and increment 0x4d8a38 until
caught up. Frame 2 resets 10000 to 2. Frames 3–120 each execute
two updates. Even with count zero, 0x495f1d calls CRT rand once
per update. The first x87 store rounds (0x550988 + 0x549684) ×
0.97 to float at 0x549684. The second rounds
`(((rand() & 63) - 32) * 0.00009765625 + old_velocity) * 0.95`
to float at 0x550988. The constants at 0x4aaa30..0x4aaa40 are
binary64. The reverse scan at 0x496011 reads the signed dword
at 0x54c680 + 32 × count even for count zero. It was 84418852
here and the count stayed zero. The positive-count update path
remains outside this observation.

## Differential checkpoints

Verified observations at 0x41d209 for the stated clock and input.
The CRC at 0x4b6530 covers 38776 bytes each time. The queue column
counts new commands. The last column is a diagnostic hash of the
primary after unlock. Starting from 0x811c9dc5, XOR each successive
little-endian dword, then multiply by 0x01000193 modulo 2³².

| Frame | CRT | Main | Effects | CRC | Queue | Primary hash |
|---:|---:|---:|---:|---|---:|---|
| 1 | 26255348 | 132 | 101 | ff42ed8c | 45 | 3daac7c1 |
| 2 | 26255348 | 133 | 156 | b9ef439b | 48 | a03d0d73 |
| 3 | 1969769998 | 134 | 247 | 469bb4e2 | 51 | dca12844 |
| 30 | 3237349356 | 161 | 1003 | d48dc67a | 48 | a6c36df0 |
| 31 | 1918219718 | 162 | 391 | 758df3b5 | 51 | 745c0a08 |
| 32 | 2582340208 | 163 | 818 | b9e0a3f2 | 51 | 88e4f405 |
| 33 | 4255876202 | 164 | 207 | d99ab479 | 45 | 463d5a09 |
| 44 | 4163284936 | 175 | 976 | 1772fa7c | 51 | dfd264f9 |
| 120 | 2321247904 | 251 | 690 | e3ae88cb | 51 | b0e687a9 |

For frame n, the baseline after the key check is 7628 + 50 × (n−1)
ms and 0x753414 is 3 × n. Primary unlocks and message polls advance
by 1 and 36 respectively. The run word remains 1.

For `check-live-loop`, regenerate the PE reference after any probe
change. Compare startup return first, then every submitted iteration
including all three RNG states, counters, CRC and byte count, queue
headers and entries, affected rows, fog and the complete primary.
Compare pointers by allocation identity and offset where guest and
host storage differ. Include a frame after the 30th so that the
30th queue is actually displayed. Continue through at least the
idle rotation and AI turns in the 120-frame run. Confirm the check
detects a deliberately broken update and a separate render change.
Use the same core path for the application and verification. Any
unported branch reached must report its original address.

**Unknown here** are menu selection preceding 0x4515e9, native OS
timing, failed locks, audio-enabled starts, player actions, other
orders, combat and later events. This idle route alone cannot close
the outstanding callback and destruction work in 3.8k.

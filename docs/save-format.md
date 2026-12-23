# Save slots and mission state

Target [legion.exe 1.00](target-manifest.md), SHA-256
`efbb2e8c5f612b9b10bbd482763c9247ed4ba1c2b1052269ff9e1a3abea9a5b8`.
Addresses are virtual addresses. The [layout](#ordered-state-spans) gives
offsets in the **uncompressed** stream. The first state byte is at 0x18.

**Verified on the original in QEMU, 2026-12-19.** The original writer and
reader ran with memory-backed files, including compression, active record
repairs and radar refresh. A separate scripted dialog run exercised label
entry, selection, empty slots and Cancel. See [reproduction](#reproduction)
for the adapters and limits. The [engine comparisons](qemu-probe.md#save-and-reload-comparison)
exercise both the file routines and mission startup in C++ and QEMU.

## Entry points

`python3 -I scripts/fpo_functions.py --csv` gives bounds for the codecs,
menu helpers and statically linked Microsoft CRT. The two file routines and
slot dialogs lack FPO start records. Their callers clean up the arguments.
The FPO record at 0x4354c9 covers the nested exception filter.

| VA | Return or FPO length | Stack argument bytes | Role |
|---|---|---:|---|
| 0x40e1d0 | RET 0x40e337 | 0 | Choose load slot |
| 0x40e340 | RET 0x40e473 | 0 | Edit save slot label and write |
| 0x4321f0 | RET 0x433a5d | 8 | SaveGame(slot, label) |
| 0x433a60 | RET 0x43550c | 4 | LoadGame(slot) |
| 0x435510 | RET 0x435578 | 4 | Separate reader of 20 + 0x3000 bytes |
| 0x4748e0 | 304 | 8 | Compress(input, output) |
| 0x474a10 | 224 | 8 | Expand(input, output) |
| 0x4758b0 | 816 | 28 | Allocate a control |
| 0x475fc0 | 80 | 4 | Find a control's label pointer by ID |
| 0x476160 | 160 | 4 | Mark control for redraw |
| 0x476aa0 | 4272 | 0 | Menu update, hit testing and key processing |
| 0x49c330 | 112 | 4 | fclose |
| 0x49c410 | 21 | 8 | fopen |
| 0x49c430 | 103 | 8 fixed | sprintf |
| 0x49c5c0 | 33 | 4 | fgetc |
| 0x49c980 | 328 | 16 | fread |
| 0x49d090 | 384 | 16 | fwrite |
| 0x49d4c0 | 254 | 12 | strncpy |
| 0x49d720 | 48 | 4 | Delete a file via DeleteFileA, IAT 0xac4550 |
| 0x49dcb0 | 46 | 8 | fputc |
| 0x49ddf0 | 187 | 4 | Uppercase a string in place |

## Slot selection and mission flow

**Verified with scripted controls.** The dialogs both open
`data\save%d.sav` (0x4b6994) in binary read mode for slots **0 through 10**,
reading only the initial 20 bytes into each available 40-byte label buffer.
The loops at 0x40e259 and 0x40e3ca compare the index against 11. The loops
at 0x40e290 and 0x40e401 register only slots **0 through 9**. Registering
the control uppercases ASCII letters in the original label buffer on the
default locale path through 0x4759b6 and 0x49de09, except when the first
character is `[`, `]` or `\` (static branch at 0x4759a9). Slot 10 therefore
keeps its original case. Both dialogs use ID 600 and GameText row 273 for
Cancel at y = 450. The [control records](memory-map.md#menu-controls-after-the-movie-pass)
have stride 960.

- **Save.** The initial label for a missing file comes from the literal
  `..Empty..` at 0x4b69a4. Type 5 controls start at (75, 160 + 27 × slot),
  490 × 22. Releasing the left button over a slot enters editing at
  0x477a30. The edit index starts at zero. The loop 0x4771b6–0x4771f7 takes
  the highest active scan code below 128 excluding 0x2a, 0x1d and 0x36
  (0x9d is compared too). An unchanged scan code is suppressed by 0x4771f9.
  Scan 0x0e backs up, 0x39 inserts a space, and other printable scans
  through 0x35 use byte table 0x4c1d70 and dword acceptance table 0x4c58a0.
  At 0x47747c the cursor is a trailing dash. Escape at 0x477314 restores
  the old text and leaves editing. Enter at 0x477215 writes the terminator,
  points +0x0c to the inline text at +0x2c and returns the ID in 0x59f890
  with AX = 1. The dialog checks signed ID < 60, fetches the label via
  0x475fc0 and calls SaveGame at 0x40e460. The editor accepts 20 characters.
  The file retains at most 19.
- **Load.** Missing labels come from GameText row 271. Type 0 controls
  center the measured label at y = 160 + 27 × slot, height 19. On left
  button release the ID goes to 0x59f890 at 0x47775b. Only a successfully
  opened slot sets the word at 0x835034 (0x40e31d–0x40e325). Selecting
  Cancel or a missing slot leaves the incoming value alone. File contents
  are not validated here.

**Inferred from disassembly.** From single-player options, 0x41c9e5 calls
0x43f7f0. Choice 1 invokes the save dialog at 0x43fafd. Choice 2 sets the
slot to −1 and invokes the load dialog at 0x43fb1b. A selection sets
0x4b95e8 = 123, 0x4b95e4 = 0 and run word 0x6e5a60 = 0 at 0x43fb2e.
0x45168f–0x451699 uses 123 to return to initialization on the single-player
campaign route. The main menu also reaches the load dialog at 0x40dc2b.

The normal path calls InitGame at 0x451646, then 0x41cd90 at 0x451656
if AX is zero. A slot other than −1 can reach LoadGame **five times**. This was verified for G11 in `check-slot-startup`.
These calls can see different global state. Check the guard at each site.

| Call | Position in the caller |
|---|---|
| 0x40f4b2 | Before 0x402ae0 and 0x40e820. Flag 0x4b5658 equal to one skips to 0x40f504. |
| 0x40ff65 | After record clears and setting 0x7ffe50 to one, before palette setup |
| 0x416941 | After SetupMission and the 0x66cd60 terrain variant adjustment, before startup radar |
| 0x416ce9 | After the signed division at 0x416cc4, before the InitGame completion log |
| 0x41cf21 | After the mission loop resets. The caller clears 0x835034 to −1 at 0x41cf29. |

During a [switch from G1 to B15](memory-map.md#loading-a-slot-during-a-mission)
the allocation table contains 0, 3, 150, 150 and 150 entries at these
reads. A previous mission can leave nonzero bank indices even on the
first two reads.

0x41c926–0x41c97a builds a 128 × 96 sample at 0x8319f0 on entering
options. A separate function at 0x435510 skips 20 bytes and reads 0x3000
bytes there without expanding them. A search for direct calls to 0x435510
in the supplied .text disassembly found none. The writer below never
serializes 0x8319f0. The use of that separate reader is **unknown**.

## File bytes

**Verified with memory-backed files.** SaveGame formats
`data//SAVE%d.SAV` from the signed low word of the slot. It opens
`data//save.tmp` for binary writing at 0x43221a. Both paths are relative
to the installation. Preserve case-insensitive lookup on hosts with
case-sensitive file systems.

| Stream | Offset | Contents |
|---|---:|---|
| Temporary | 0 | Four bytes `SAVE` from 0x4b8280, written at 0x432262 |
| Temporary | 4 | 20-byte label, zero-padded by strncpy, byte 19 forced to zero at 0x432291 |
| Temporary | 0x18 | 310 ordered writes, each with element size one |
| Final | 0 | Same 20-byte label in the clear, written at 0x433a26 |
| Final | 0x14 | Compressed temporary stream, including both `SAVE` and the inner label, through EOF |

SaveGame clears the dword at 0x83a404 before the first state write
(0x4322a3). It closes the temporary file at 0x433981, opens the final
file for writing at 0x433992 and reopens the temporary file for reading
at 0x4339d8. It calls the encoder at 0x433a30, closes final then temporary,
and deletes the temporary file at 0x433a4f. The complete temporary file
is **0x239d7a bytes (2,334,074)**. There is no separate size, version,
checksum or thumbnail field in this writer.

### Compression

The encoder at 0x4748e0 and decoder at 0x474a10 each initialize 0x2000
dwords at 0x5acd20 to 0x20202020. Start the two previous bytes `a, b`
at zero. Their order matters. The index at 0x474934–0x47493b and
0x474a78–0x474a7d is `(a << 7) ^ b` with unsigned bytes, so the high
bit of `b` overlaps the low bit of shifted `a`.

1. For each group of at most eight input bytes emit one flag byte and
   then the literals in input order. Count bits from least significant
   to most significant.
2. For each input byte `x`, set its flag bit when `table[index] == x`.
   Otherwise leave the bit clear, set `table[index] = x` and append
   `x` as a literal. Advance `a, b` to `b, x` in both cases.
3. Flush full groups at 0x474975 and a nonempty partial group at
   0x4749d0. Unused flag bits are zero. This payload ends with two
   bytes in the last group.
4. The decoder reads one flag at 0x474a36 or 0x474ad4. A one supplies
   the predicted byte. A zero reads a literal and updates the table.
   EOF on a flag or on the next requested literal returns at 0x474ae5.

The maximum encoded size including the outer label is 2,625,854 bytes
if every input byte is a literal. The VCLZ bank decoder at 0x475120
uses a different format.

## Restoring state

LoadGame pushes `LoadGame().` to the 64-slot trace 0x4e7358, advancing
word 0x507488 modulo 64. It opens the slot at 0x433ae6, creates the
temporary output at 0x433b15 and reads the 20-byte outer label at
0x433b49. The decoder at 0x433b53 runs to EOF. After closing both files
and reopening the temporary file at 0x433b77, it compares all four
signature bytes at 0x433bad–0x433bcf. It reads the inner label, clears
0x83a404 at 0x433bff and processes the same spans in the same order as
SaveGame. Changing only the outer label had no effect on the restored state.

**Callback repairs.** Immediately after reading entry 31, the loader
iterates each signed high index inclusively from zero. For every active
record, copy the following dwords from the **current** game tables.
Inactive records and records above the high index keep their saved bytes.
The game also copies inactive records to disk. Treat saved addresses as
32-bit guest values.

| Loop VA | Record base / stride | High word | Active test and type | Source VA + type × stride | Destination offsets |
|---|---|---|---|---|---|
| 0x433e7f | 0x67fe10 / 0x6d0 | 0x6e5b38 | word +0 nonzero, signed word +2 | 0x4c0894 + type × 76 | +0xc8, +0xcc |
| 0x433eee | 0x805df0 / 0xe0 | 0x83a402 | dword +0 nonzero, dword +4 | 0x4bb7e0 + type × 516 | +0x94 |
| 0x433f3a | 0x71b600 / 0x410 | 0x804310 | dword +0 nonzero, dword +4 | 0x4c1740 + type × 32 | +0x98, +0x9c, +0xa0 |

These are `GameTables::units` +0x3c, `buildings` +0x28 and `effects` +0x10.
0x433fab resumes reading at entry 32. After the last read, LoadGame closes
and deletes the temporary file and writes words in this order at
0x435422–0x435491.

| VA | Value |
|---|---|
| 0x6df3d4 | 1 |
| 0x7733b0 | 3 |
| 0x83a3f2 | 1 before radar refresh |
| 0x83a400 | 3 |
| 0x71b300 | 10 |
| 0x852b14 | 1 |
| 0x71b5e0 | First four words −1, remaining six unchanged |
| 0x716770 | 55 zero words |

0x435493 calls [ReDrawRadar](memory-map.md#redrawradar) and 0x435498
pops the trace. The observed 0x83a3f2 after the refresh was zero. The
only serialized RNG cursor is 0x90a27c. The effects cursor 0x9d49c0 and
CRT state 0x4d97f0 survive the reads. ReDrawRadar itself can consume CRT
draws when 0x4af678 is positive.

### Error paths

- **Verified.** A missing slot (0x433af2) or failed temporary reopen
  (0x433b83) returns with the trace index restored and no state reads.
  On a mismatched inner signature 0x4354ac closes the temporary file,
  leaves it undeleted and returns without the radar refresh.
- **Inferred.** The temporary writer open at 0x433b15 returns in EDI,
  yet 0x433b1f tests ESI, the original slot stream. No ordinary
  temporary-writer error return was established. The writer calls
  0x405060 on failures at 0x43224e, 0x4339c6 and 0x433a15 with
  `SaveGame(): Can't Open File` and line numbers 0x4547, 0x46ba and
  0x46bf in `GAME.C`.
- **Unknown.** Native disk failures, short-read outcomes, exception
  handling and invalid record indices. The fixed reads ignore their
  return values. A port must bound-check untrusted sizes and indices
  before using them.

## Mapping the spans to the engine

- Entries 10–13 and 19–21 are the seven [map layers](data-formats.md#map-layers--verified-on-all-48-installed-sets)
  in live memory. `MapLayers::l` and `MissionStart::grid_8352f0` both
  represent the single guest range at 0x8352f0 (entry 11). Entry 22 is
  the current coordinate count. 0x40faeb clears it after briefing while
  preserving entries 19–21. Entry 31 at 0x804310 also names
  `ObjectWorld::last`. Synchronize these fields across their C++ views.
- Entries 26–28 preserve 800 buildings, 180 units and 220 effects.
  A building's [current and previous animation banks](memory-map.md#campaign-state-in-a-live-slot)
  at +0x3c and +0x40 are dword addresses in the controlled graphics
  allocations.
  Entry 32 holds ten 0x510-byte records. Entry 33 holds thirteen
  0x2ef4-byte records. Entries 86 and 87 include the two 80 × 80 word
  dependency tables, even though they come from installed files.
- Entries 156–165 use `MissionInput::history` indices **1, 2, 3, 4, 5,
  8, 6, 7, 10, 0** in that order. The two other
  [startup input](memory-map.md#startup-input-and-return) columns
  0x6e73c0 and 0x803c60 are absent. The ten larger arrays at entries
  167–176 are read at 0x44a8c2–0x44a950.
- Entries 177 and 181–184 give the main table cursor and two camera
  coordinate pairs. Entries 186 and 258 repeat the live deck. Entry 187
  contains all opening hand slots. Entries 213–217 are the three-dword
  arrays TriggerType, TriggerVal, TriggerEffect, TriggerData and
  TriggerTime (0x403713, 0x403767, 0x4037bb, 0x40380f, 0x403866).
  The HowToWin data words at 0x71a168, 0x71b328, 0x71b324 and 0x71b32c
  are absent.
- Entries 226–228 contain the team names, 64 × 42-byte pending commands
  and 128 × 64 × 44-byte message records. Entries 240–247 map to
  `MissionReset::counters_40f5c0` indices 0, 1, 3, 5, 4, 2, 6, 7.
  Entry 248 contains only the first eight dwords at 0x9d5a20. Entries
  249–256 and 263 use `counters_40f5f6` indices 0–7 and 10.
- Entries 273–279, 281–282 and 287 extend some seven-element C++ arrays
  to eight. Entry 285 is 106 bytes at 0x8750f0. Entry 297 contains all
  6867 × 100-byte pool records. The 0xf54, 0x7aa and 0x3d5 sizes
  near the end each contain 981 elements at widths four, two and one.
  Preserve the exact lengths and tails even when the C++ view differs.
  An opaque byte range whose meaning remains unknown can still be
  checked against a saved stream.

## Reproduction

The original-only runs used a temporary scenario through
`checks/probe.py` and a separate Python comparison. The probes and raw
outputs were kept outside the repository. The following details allow a
permanent comparison to regenerate the same references. Run from the
workspace root with the manifest executable. No installed save was opened
for writing. These synthetic states use no mission, side or Siege.ini.

1. Use the existing multiboot image and stack at 0x3ff000. Redirect
   0x49c410 to return six consecutive in-memory CRT FILE structures, each
   32 bytes long. Redirect 0x49c330 to count and return zero, and IAT
   0xac4550 to count and return one with RET 4. Keep the original
   `fread`, `fwrite`, `fgetc`, `fputc`, `sprintf`, `strncpy`, codecs,
   callback repairs and 0x41e0e0. The FILE dwords at +0, +4, +8, +12,
   +24 hold cursor, remaining size, base, flags and capacity. Use
   0x300000 capacity with flags 0x142 for writers and 0x141 for readers.
   The string-stream flag makes 0x49dd10 return EOF after the buffer.
2. Serve the temporary writer (0x1000000), slot writer (0x1400000),
   temporary reader, slot reader, decoded writer (0x1800000), then decoded
   reader. Start both temporary readers at the buffer base with 0x239d7a
   remaining. Use the actual slot writer length for the slot reader.
3. Begin with the mapped executable. For stamped cases, in span order,
   set byte `i` of span `j` to `(31*j + 17*i + 45) & 255` at its first
   five bytes where present, midpoint rounded down and last byte.
   Write dword 0x23456789 to 0x83a404, zero dword 0x4af678 and word
   0x668cce, and set dword 0x83e4d0 to 2. Set all three signed high
   indices to 2 for stamped cases or −1 otherwise.
4. For rows 0–3 in each of the three record tables, set the active field
   to one except row 1, which gets zero. Assign unit types 2, 3, 8, 9,
   building types 1, 3, 4, 5 and effect types 4, 11, 29, 13. Set each
   callback or bank dword at offset `k` to `0x1234a000 + 256*row + k`.
   Call 0x4321f0 with the indicated slot and label. Compare the raw file,
   encoded file and all 32768 dictionary bytes.
5. After saving, fill the 310 destinations with 0xa5. Set 0x83a404 to
   0x76543210, 0x4d97f0 to 0x87654321, 0x9d49c0 to 0x65432109 and
   0x507488 to 63. Call 0x433a60 and compare the decoded stream, dictionary,
   all state spans, status words, trace and radar grids. The two valid
   reads left `LoadGame().` in slot 63 and `ReDrawRadar()` in slot 0
   with trace index 63. Each successful pair opened and closed six
   streams and deleted both temporary files.

| Slot | Stamp | Label | Final file bytes | Change before reading | Observed result |
|---:|---|---|---:|---|---|
| 3 | Yes | `Extended trial label with bytes` | 294480 | None | `Extended trial labe` plus NUL, rows 0 and 2 repaired |
| 0 | No | `G1` | 292082 | Change outer byte 0 to 0x23 | All state reads, no row repairs |
| 9 | Yes | Empty | 294464 | Change first compressed literal at 0x15 to 0x23 | Rejected after four decoded bytes read, state untouched |

Slot 3 reproduced SHA-256
`3825f13f5e327a8c5c9086ace42fd2e279de4869a8bcc29798f58237036c96d1`
on a fresh run. The comparison detected an intentional change to bit 0
of the first flag at file offset 0x14. Replacing the forced NUL at
temporary offset 0x17 with `?` in the independent encoder also failed
the dictionary comparison.

A separate read set the low word at each occurrence of 0x8574f8,
0x4afa58, 0x6df160, 0x834a80 and the dword at 0x6df3b0 to the span
index plus one. The loaded values were 201, 259, 223, 213 and 219,
respectively. With mode 0, dword 0x83e4d0 = 2, saved dword 0x4af678 = 1,
0x7f7e30 filled with 23 and the default zero remap, ReDrawRadar consumed
256 draws from CRT seed 0x87654321, ended at **0x48564021** and cleared
78 distinct rows of 0x85a760. The main cursor loaded as 729. The effects
cursor retained 0x65432109. Returning null from the first or third fopen
tested the missing slot and temporary reopen paths.

### Dialog reproduction

The dialog scenario used the same file adapters. It supplied no existing
saves, then exposed the freshly written slot 3 to the load dialog. Supply
GameText rows 250, 271, 273 and 401 from the installation. Use 0x475740
for the control reset, skip movie work 0x476b12–0x476d19 and suppress
drawing, presentation and menu teardown at 0x494060, 0x493060, 0x4757c0,
0x493080, 0x476200, 0x494170 and 0x493f20. Set 0x4b95f0 to zero.
Provide one sample per 0x450bf0 call, supplying X, Y and left at 0x406000,
0x406140 and 0x406280, with the current scan word at 0x71b3e0 + 2 × code.
Run the original 0x40e340 and 0x40e1d0, including 0x476aa0's input branch.

- Press then release at (135, 245). Subsequent scans in hex
  `1e 1e 00 30 0e 39 2e 1c` yielded `A C` in both labels. The held A
  did not repeat. A zero sample means no key. The saved control was type 5,
  ID 3 at (75, 241), size 490 × 22.
- The load control for `A C` was type 0 at (301, 241), size 37 × 19.
  Press then release at (320, 245) selected 3. Separate releases over
  an unopened slot at y = 272 or Cancel at y = 456 left the slot at −1.
- Alternating A and B 24 times and pressing Enter left 20 characters in
  the control and 19 in both labels. Escape after A and B restored
  `..EMPTY..` and returned to the dialog without opening a writer.

The separate `check-save` comparison covers the actual G11 state and four
post-load frames. `check-slot-startup` compares the five reads from a fresh
start and 120 frames. [`check-save-orders`](qemu-probe.md#save-and-reload-after-orders)
also compares 120 frames of input after restoring a campaign in place,
then starts again from the slot in QEMU and through both SDL launch paths.
The tests create their own slots and temporary files. Truncation,
oversized expansion and invalid callback indices stop
the C++ loader before an invalid memory access. I/O failures that could
not yield valid game state are reported by the launcher. Neither the
original format nor this port authenticates the file.

## Ordered state spans

All columns except the zero-based entry number are hexadecimal. The
second column is the offset in the temporary stream. Append each span
verbatim in order. The 310 spans contain 294 distinct ranges and 16
exact repeats. The search found no partially overlapping ranges.

To recover the table, inspect `objdump -d --start-address=0x4321f0
--stop-address=0x43550d gamedata/legion.exe`. Between 0x4322a3
and 0x433980, take the four pushes preceding each call to 0x49d090.
In instruction order they are ESI, length, 1 and VA. Starting at
0x433bff and ending before 0x43540c, the corresponding 0x49c980
calls give the same ordered pairs. All 620 operand sequences and
relative call targets were checked against the file bytes in .text
at VA minus 0x400c00.

```text
  #    raw     VA  bytes  write   read
  0 000018 834f88 000002 4322b3 433c13
  1 00001a 803c40 000002 4322c5 433c25
  2 00001c 719fa4 000004 4322d7 433c37
  3 000020 6cdf10 000002 4322e9 433c49
  4 000022 8046ec 000002 4322fb 433c5b
  5 000024 5474a0 000002 43230d 433c6d
  6 000026 5474b4 000002 43231f 433c7f
  7 000028 668ccc 000002 432331 433c91
  8 00002a 8574f8 000002 432343 433ca3
  9 00002c 70db34 000002 432355 433cb5
 10 00002e 773450 008000 43236a 433cca
 11 00802e 8352f0 004000 43237f 433cdf
 12 00c02e 67bd90 004000 432394 433cf4
 13 01002e 84a500 008000 4323a9 433d09
 14 01802e 6d3920 004000 4323be 433d1e
 15 01c02e 83a4d0 004000 4323d3 433d33
 16 02002e 8464f0 004000 4323e8 433d48
 17 02402e 66da10 004000 4323fd 433d5d
 18 02802e 672d80 008000 432412 433d72
 19 03002e 6df710 001770 432427 433d87
 20 03179e 6e5c50 001770 43243c 433d9c
 21 032f0e 6e4e80 000bb8 432451 433db1
 22 033ac6 754f74 000002 432463 433dc3
 23 033ac8 7f7e30 004000 432478 433dd8
 24 037ac8 78bdd0 004000 43248d 433ded
 25 03bac8 7fbe50 004000 4324a2 433e02
 26 03fac8 805df0 02bc00 4324b7 433e17
 27 06b6c8 67fe10 04ca40 4324cc 433e2c
 28 0b8108 71b600 037dc0 4324e1 433e41
 29 0efec8 83a402 000002 4324f3 433e53
 30 0efeca 6e5b38 000002 432505 433e65
 31 0efecc 804310 000002 432517 433e77
 32 0efece 75baa0 0032a0 43252c 433fb8
 33 0f316e 6e75c0 026264 432541 433fcd
 34 1193d2 834f90 000002 432553 433fdf
 35 1193d4 858514 000002 432565 433ff1
 36 1193d6 6729b0 000002 432577 434003
 37 1193d8 8464ee 000002 432589 434015
 38 1193da 66d418 000002 43259b 434027
 39 1193dc 78bd70 000002 4325ad 434039
 40 1193de 6ccad8 000004 4325bf 43404b
 41 1193e2 6df700 000002 4325d1 43405d
 42 1193e4 6df702 000002 4325e3 43406f
 43 1193e6 66cda4 000002 4325f5 434081
 44 1193e8 66cda6 000002 432607 434093
 45 1193ea 835150 000002 432619 4340a5
 46 1193ec 66ccf4 000002 43262b 4340b7
 47 1193ee 6df3b0 000004 43263d 4340c9
 48 1193f2 7fbe30 000010 43264f 4340db
 49 119402 7f7df0 000010 432661 4340ed
 50 119412 78bd80 000010 432673 4340ff
 51 119422 7554c0 000010 432685 434111
 52 119432 853030 000010 432697 434123
 53 119442 834a00 000020 4326a9 434135
 54 119462 716d70 000010 4326bb 434147
 55 119472 716640 000010 4326cd 434159
 56 119482 716660 000010 4326df 43416b
 57 119492 6683d0 000010 4326f1 43417d
 58 1194a2 763380 000010 432703 43418f
 59 1194b2 754f80 000020 432715 4341a1
 60 1194d2 66d3d0 000020 432727 4341b3
 61 1194f2 834fa0 000010 432739 4341c5
 62 119502 804320 000010 43274b 4341d7
 63 119512 7533d0 000010 43275d 4341e9
 64 119522 803c30 000010 43276f 4341fb
 65 119532 66d3b0 000010 432781 43420d
 66 119542 6df3c0 000010 432793 43421f
 67 119552 7ffe60 000020 4327a5 434231
 68 119572 8350d0 000010 4327b7 434243
 69 119582 804700 000010 4327c9 434255
 70 119592 85e7d0 000010 4327db 434267
 71 1195a2 71b330 000010 4327ed 434279
 72 1195b2 70db20 000010 4327ff 43428b
 73 1195c2 803180 000010 432811 43429d
 74 1195d2 716d50 000010 432823 4342af
 75 1195e2 672d60 000010 432835 4342c1
 76 1195f2 77b490 000010 432847 4342d3
 77 119602 6df140 000010 432859 4342e5
 78 119612 83a410 0000a0 43286e 4342fa
 79 1196b2 753440 000080 432883 43430f
 80 119732 7533e0 000020 432895 434321
 81 119752 852b20 000500 4328aa 434336
 82 119c52 834a80 000500 4328bf 43434b
 83 11a152 6724b0 000500 4328d4 434360
 84 11a652 754fb0 000500 4328e9 434375
 85 11ab52 6683f0 000500 4328fe 43438a
 86 11b052 716d80 003200 432913 43439f
 87 11e252 8532e0 003200 432928 4343b4
 88 121452 70db80 0000a0 43293d 4343c9
 89 1214f2 83a350 0000a0 432952 4343de
 90 121592 773440 000010 432964 4343f0
 91 1215a2 77b470 000010 432976 434402
 92 1215b2 77b460 000010 432988 434414
 93 1215c2 77b480 000010 43299a 434426
 94 1215d2 8030f0 000010 4329ac 434438
 95 1215e2 803100 000010 4329be 43444a
 96 1215f2 85a730 000010 4329d0 43445c
 97 121602 859720 000010 4329e2 43446e
 98 121612 70db50 000008 4329f4 434480
 99 12161a 803c10 000010 432a06 434492
100 12162a 803c20 000010 432a18 4344a4
101 12163a 8031a0 000288 432a2d 4344b9
102 1218c2 6e5c30 000010 432a3f 4344cb
103 1218d2 70d860 000010 432a51 4344dd
104 1218e2 70db40 000010 432a63 4344ef
105 1218f2 70d840 000010 432a75 434501
106 121902 7733fe 000002 432a87 434513
107 121904 839330 000002 432a99 434525
108 121906 83a344 000002 432aab 434537
109 121908 83a400 000002 432abd 434549
110 12190a 66ccf2 000002 432acf 43455b
111 12190c 7733b0 000002 432ae1 43456d
112 12190e 83a3f4 000002 432af3 43457f
113 121910 85e76a 000002 432b05 434591
114 121912 85e768 000002 432b17 4345a3
115 121914 80315c 000002 432b29 4345b5
116 121916 7166a4 000002 432b3b 4345c7
117 121918 66cdc8 000002 432b4d 4345d9
118 12191a 66d194 000002 432b5f 4345eb
119 12191c 834fb4 000002 432b71 4345fd
120 12191e 834fb2 000002 432b83 43460f
121 121920 853044 000002 432b95 434621
122 121922 853028 000002 432ba7 434633
123 121924 7733b2 000002 432bb9 434645
124 121926 7733ae 000002 432bcb 434657
125 121928 6df160 000050 432bdd 434669
126 121978 6dd208 000002 432bef 43467b
127 12197a 66cdd0 0003c0 432c04 434690
128 121d3a 67fde0 000018 432c16 4346a2
129 121d52 66cd30 000010 432c28 4346b4
130 121d62 6dd280 000010 432c3a 4346c6
131 121d72 803e60 000010 432c4c 4346d8
132 121d82 803c50 000010 432c5e 4346ea
133 121d92 6cc860 000010 432c70 4346fc
134 121da2 7ffe90 000010 432c82 43470e
135 121db2 67fda0 000010 432c94 434720
136 121dc2 803170 000010 432ca6 434732
137 121dd2 78bdc0 000010 432cb8 434744
138 121de2 77b4e0 000280 432ccd 434759
139 122062 6dd2c0 000010 432cdf 43476b
140 122072 6dd2f0 001e00 432cf4 434780
141 123e72 6cc880 0000c0 432d09 434795
142 123f32 66d400 000010 432d1b 4347a7
143 123f42 66d3c0 000010 432d2d 4347b9
144 123f52 67fdd0 000010 432d3f 4347cb
145 123f62 8392f0 000010 432d51 4347dd
146 123f72 75a9e0 000010 432d63 4347ef
147 123f82 75a9d0 000010 432d75 434801
148 123f92 753400 000010 432d87 434813
149 123fa2 753420 000010 432d99 434825
150 123fb2 71b2f0 000010 432dab 434837
151 123fc2 71b310 000010 432dbd 434849
152 123fd2 716740 000010 432dcf 43485b
153 123fe2 716760 000010 432de1 43486d
154 123ff2 7ffedc 000002 432df3 43487f
155 123ff4 7533c6 000002 432e05 434891
156 123ff6 762f70 000200 432e1a 4348a6
157 1241f6 763170 000200 432e2f 4348bb
158 1243f6 66d420 000200 432e44 4348d0
159 1245f6 75ed50 000200 432e59 4348e5
160 1247f6 8040d0 000200 432e6e 4348fa
161 1249f6 78bb70 000200 432e83 43490f
162 124bf6 6cdf20 000200 432e98 434924
163 124df6 6ccd00 000200 432ead 434939
164 124ff6 852910 000200 432ec2 43494e
165 1251f6 6ccb00 000200 432ed7 434963
166 1253f6 70e340 000010 432ee9 434975
167 125406 857510 001000 432efe 43498a
168 126406 8564f0 001000 432f13 43499f
169 127406 71a2e0 001000 432f28 4349b4
170 128406 859730 001000 432f3d 4349c9
171 129406 839340 001000 432f52 4349de
172 12a406 858520 001000 432f67 4349f3
173 12b406 755860 001000 432f7c 434a08
174 12c406 75aa10 001000 432f91 434a1d
175 12d406 67ad90 001000 432fa6 434a32
176 12e406 753bf0 001000 432fbb 434a47
177 12f406 90a27c 000004 432fcd 434a59
178 12f40a 77b762 000002 432fdf 434a6b
179 12f40c 853050 000280 432ff4 434a80
180 12f68c 6df3e0 000320 433009 434a95
181 12f9ac 7168ce 000002 43301b 434aa7
182 12f9ae 71693e 000002 43302d 434ab9
183 12f9b0 859528 000002 43303f 434acb
184 12f9b2 85952a 000002 433051 434add
185 12f9b4 7534c0 000010 433063 434aef
186 12f9c4 4afa58 000080 433078 434b04
187 12fa44 75ba20 000080 43308d 434b19
188 12fac4 70db60 000010 43309f 434b2b
189 12fad4 6dd2a0 000010 4330b1 434b3d
190 12fae4 719f90 000010 4330c3 434b4f
191 12faf4 6dd180 000010 4330d5 434b61
192 12fb04 8046d0 000010 4330e7 434b73
193 12fb14 66d8f0 000010 4330f9 434b85
194 12fb24 9e2d84 000004 43310b 434b97
195 12fb28 994978 000004 43311d 434ba9
196 12fb2c 85e76c 000004 43312f 434bbb
197 12fb30 8046f0 000004 433141 434bcd
198 12fb34 8046e8 000004 433153 434bdf
199 12fb38 85e77a 000002 433165 434bf1
200 12fb3a 8574f8 000002 433177 434c03
201 12fb3c 8046ec 000002 433189 434c15
202 12fb3e 6cdf10 000002 43319b 434c27
203 12fb40 83a350 0000a0 4331b0 434c3c
204 12fbe0 70db80 0000a0 4331c5 434c51
205 12fc80 70db34 000002 4331d7 434c63
206 12fc82 66cd60 000002 4331e9 434c75
207 12fc84 835040 000014 4331fb 434c87
208 12fc98 8349f0 000002 43320d 434c99
209 12fc9a 6683f0 000500 433222 434cae
210 13019a 754fb0 000500 433237 434cc3
211 13069a 6724b0 000500 43324c 434cd8
212 130b9a 834a80 000500 433261 434ced
213 13109a 70d880 00000c 433273 434cff
214 1310a6 8040c0 00000c 433285 434d11
215 1310b2 70d830 00000c 433297 434d23
216 1310be 67fdb0 00000c 4332a9 434d35
217 1310ca 66cd20 00000c 4332bb 434d47
218 1310d6 6df3b0 000004 4332cd 434d59
219 1310da 753414 000004 4332df 434d6b
220 1310de 835260 000020 4332f1 434d7d
221 1310fe 7f7e00 000020 433303 434d8f
222 13111e 6df160 000050 433315 434da1
223 13116e 6dd208 000002 433327 434db3
224 131170 66cdd0 0003c0 43333c 434dc8
225 131530 67fde0 000018 43334e 434dda
226 131548 78b770 000400 433363 434def
227 131948 671a20 000a80 433378 434e04
228 1323c8 79fdf0 058000 43338d 434e19
229 18a3c8 803c48 000002 43339f 434e2b
230 18a3ca 67fd94 000002 4333b1 434e3d
231 18a3cc 83a3f6 000002 4333c3 434e4f
232 18a3ce 66ccf0 000002 4333d5 434e61
233 18a3d0 834f94 000002 4333e7 434e73
234 18a3d2 66d910 000100 4333fc 434e88
235 18a4d2 668910 000002 43340e 434e9a
236 18a4d4 4af678 000004 433420 434eac
237 18a4d8 4af82c 000004 433432 434ebe
238 18a4dc 4af8f8 000004 433444 434ed0
239 18a4e0 4af8fc 000004 433456 434ee2
240 18a4e4 92ab30 000020 433468 434ef4
241 18a504 9d5a00 000020 43347a 434f06
242 18a524 9d49a0 000020 43348c 434f18
243 18a544 9d5ff0 000020 43349e 434f2a
244 18a564 9094e0 000020 4334b0 434f3c
245 18a584 994980 000020 4334c2 434f4e
246 18a5a4 9d6b70 000020 4334d4 434f60
247 18a5c4 9d5aa0 000020 4334e6 434f72
248 18a5e4 9d5a20 000020 4334f8 434f84
249 18a604 9d5ac0 000020 43350a 434f96
250 18a624 9d5a70 000020 43351c 434fa8
251 18a644 9094c0 000020 43352e 434fba
252 18a664 909510 000020 433540 434fcc
253 18a684 92ab00 000020 433552 434fde
254 18a6a4 90a240 000020 433564 434ff0
255 18a6c4 9d62e0 000020 433576 435002
256 18a6e4 9d49d0 000020 433588 435014
257 18a704 90a264 000004 43359a 435026
258 18a708 4afa58 000080 4335af 43503b
259 18a788 4afad8 000004 4335c1 43504d
260 18a78c 4afadc 000004 4335d3 43505f
261 18a790 4afbb4 000004 4335e5 435071
262 18a794 9094b0 000004 4335f7 435083
263 18a798 9d6340 000020 433609 435095
264 18a7b8 90aad0 000020 43361b 4350a7
265 18a7d8 9e2d90 000020 43362d 4350b9
266 18a7f8 9dbbd0 000020 43363f 4350cb
267 18a818 9e2520 000020 433651 4350dd
268 18a838 9e2550 000020 433663 4350ef
269 18a858 9d5a44 000004 433675 435101
270 18a85c 92ab58 000004 433687 435113
271 18a860 90a5c0 000400 43369c 435128
272 18ac60 90a9d0 000100 4336b1 43513d
273 18ad60 6dd210 000020 4336c3 43514f
274 18ad80 6dd250 000020 4336d5 435161
275 18ada0 5bb500 000020 4336e7 435173
276 18adc0 6665f0 000020 4336f9 435185
277 18ade0 665660 000020 43370b 435197
278 18ae00 666610 000010 43371d 4351a9
279 18ae10 8781e0 000020 43372f 4351bb
280 18ae30 4b8b28 000020 433741 4351cd
281 18ae50 875160 000010 433753 4351df
282 18ae60 8753d0 000010 433765 4351f1
283 18ae70 874d70 000350 43377a 435206
284 18b1c0 4b9028 000002 43378c 435218
285 18b1c2 8750f0 00006a 43379e 43522a
286 18b22c 8750e0 000002 4337b0 43523c
287 18b22e 8750d0 000010 4337c2 43524e
288 18b23e 4c2350 000f54 4337d7 435263
289 18c192 4c32a4 000002 4337e9 435275
290 18c194 4c32a8 000004 4337fb 435287
291 18c198 4c32b0 000f54 433810 43529c
292 18d0ec 4c4204 000002 433822 4352ae
293 18d0ee 5bbce0 000054 433834 4352c0
294 18d142 666620 000640 433849 4352d5
295 18d782 5bd156 000002 43385b 4352e7
296 18d784 5bbd40 0000e0 433870 4352fc
297 18d864 5bdbf0 0a7a6c 433885 435311
298 2352d0 5bb520 000002 433897 435323
299 2352d2 665690 000f54 4338ac 435338
300 236226 5bcd80 0003d5 4338c1 43534d
301 2365fb 667f00 0003d5 4338d6 435362
302 2369d0 5bbe20 000f54 4338eb 435377
303 237924 5bb530 0007aa 433900 43538c
304 2380ce 666cc0 000f54 433915 4353a1
305 239022 5bd440 0007aa 43392a 4353b6
306 2397cc 665680 000004 43393c 4353c8
307 2397d0 667c20 0002d4 433951 4353dd
308 239aa4 5bd160 0002d4 433966 4353f2
309 239d78 667c14 000002 433978 435404
```

# Installed data formats

Addresses are VAs in the [pinned executable](target-manifest.md).
Run `ctest --test-dir build -V -R check-map` for the comparisons below.

The [executable survey](executable-survey.md) covers bitmaps, alternate
text and missions, the VFIXMEM resource and the search for a consumer
of `gene.gp`. The [save layout](save-format.md) covers slot headers,
predictor compression, callback repairs and all 310 state spans.
The installed `gene.gp` has no identified parser in this PE. Treat its
role as unknown until a caller is found.

## Map layers — verified on all 48 installed sets

The mission routine at 0x402ae0 (FPO 2160 bytes, 4 argument bytes)
sign-extends the map word at 0x6cdf10. At 0x402c45–0x402d06 it calls
sprintf (0x49c430) with DATA paths ending in .%03d. The calls at
0x402d07–0x402d84 load these tables in order.

| Stem | Filename VA | Table VA | Bytes |
|---|---|---|---:|
| MAPT | 0x70e600 | 0x773450 | 32768 |
| MAPL | 0x6df100 | 0x8352f0 | 16384 |
| MAPO | 0x668cb0 | 0x67bd90 | 16384 |
| MAPOVL | 0x85a740 | 0x84a500 | 32768 |
| MAPCX | 0x716680 | 0x6df710 | 6000 |
| MAPCY | 0x78bda0 | 0x6e5c50 | 6000 |
| MAPCT | 0x70d890 | 0x6e4e80 | 3000 |

Each file is copied in full without skipping a header. File sizes here
describe this installation. The original obtains each size at runtime.
Map 12 has mixed-case names including Mapt.012. At 0x402d85–0x402d93
the little-endian word at MAPCX + 5998 is copied to 0x754f74.
It supplies the initial coordinate count below. The last length at 0xa133c0 is 3000.

At 0x408360 (FPO 224 bytes, 8 argument bytes) the successful local path
opens and closes the file, clears and fills a 36-byte stat buffer at
0x4dabf0, takes the signed size at +20 and stores it at 0xa133c0.
The buffer is cleared before the first open. Positive sizes and a non-null
destination reach a second open and fread(destination, 1, size, file)
at 0x40841d. After close, EAX holds the destination. Missing-file drive
fallback at 0x40838a and invalid lengths are outside this comparison.
The port rejects unsupported lengths before writing to fixed-size tables.

## Missions.ini — verified selection for the installed campaigns

0x402b9a selects G for zero at 0x5474b4 and B for nonzero in single
player. 0x402bbe formats %cMission %d at 0x4da760. The profile integer
calls read Map (default 999) at 0x402bef and Difficulty (default 9) at
0x402c3f. Map is stored as a word at 0x6cdf10 and 0x50747c and sign
extended to 0xa239d0. Difficulty goes to 0x8046ec and 0x507484 as words.
The installed GMission 5 section follows GMission 15 and selects map 17.
ZMission 17 earlier in the file does not select that mission.

Both campaigns matched for missions 1–15 through 0x402d93. The profile
adapter supplies installed decimal keys and zero defaults for absent ruin fields. Windows profile
syntax, duplicate keys, missing sections and the
999 retry at 0x402c07 remain unverified. See the next stage below.

## Map preparation — verified through 0x402e06

At 0x402d94, 0x438f50 (FPO 96 bytes, no parameters) indexes x*128+y.
The MAPT word becomes (word XOR key) minus y modulo 65536. The key
starts at 30000 and decreases once per cell. MAPL bytes XOR with x.

The MAPCX tail copied to 0x754f74 is the signed input count for
0x421740. This routine and 0x421660 lack FPO entries. Their returns are
at 0x42189c and 0x42173d. The former clears 0x6d3920, scatters MAPCT
bytes using signed MAPCX and MAPCY words, resets the count, then scans
in increasing x and y. Nonzero types seek MAPL value 1 at the cell,
then x−4, y−4, x+4, y+4 in order within bounds. The scratch byte is
cleared. The three-argument append at 0x421660 rejects duplicate triples
and stops at 3000. Unused list bytes survive. The additional MAPL check
at 0x4216a5 always accepts this caller's selected cells. Other callers
of 0x421740 (0x43807a, 0x438b75, 0x438bcd, 0x46e1e6) remain untested.

0x402d9e–0x402e06 clears byte grids 0x70e620 and 0x668cf0 by row.
It clears words at 0x672d80 and bytes at 0x66da10 by cell, writing
0x00ff and 1 respectively when dword 0x92ab5c equals 2. Its gameplay
meaning is unknown. The direct probe sets that input to 2 for odd map
IDs and 0 otherwise to exercise both branches. Campaign runs use 0.

## Campaign terrain and coordinate tables — verified through 0x402fd7

With zero at 0x803c40 and 0x719fa4, the Terrain integer at
0x402e19 goes to word 0x70db34. The call at 0x402e3d consumes one draw
even when a later assignment overrides its effect. Dword 0x4adb34 becomes
((old + (draw & 1) + 1) & 7) + 1. Word 0x66cd60 becomes 2 for cycle
3 or 8 and 0 otherwise. Terrain 1 overrides it to 1. Next, 0x402e93 clears
it for mission 1 (word 0x8574f8, loaded by the caller at 0x40f4f0).
Terrain 0 then sets it to 5 and terrain 3 sets it to 0. Its use by later display code is unknown.

At 0x402f19 the only call to 0x46e1f0 passes 128, 128, 1. It overwrites
argument three and uses 0x4463d0 (SHRD, SAR, IDIV) for signed 16.16
division. Each pass packs the first coordinate into the upper half of
a dword and the second into the lower half. Stores at 0x46e2a5 and
0x46e365 write 0x7633a0 and 0x77b770 with 512-byte strides. Both
tables are identity mappings for this call. Neither function has an FPO
entry. Other fixed-point division callers have not been compared.

The three zero-default profile calls at 0x402f32, 0x402f4f and 0x402f70
store RuinType at 0x753854 and RuinX/Y at 0x6dd2d8/0x6dd2dc. Only
MMission 3 sets these in this installation, so nonzero values are untested.
Eight 60-byte buffers are cleared from 0x803e80 before the first string read.

## Campaign briefing and map objects — verified through RET at 0x403346

The eight calls at 0x402ffa–0x4030cd use GetPrivateProfileStringA via
0xac4520 with Brief1 through Brief8, an empty default, 60-byte buffer
stride and capacity argument 59. The installed sections provide the first
four lines. The check supplies trimmed bytes through a profile adapter.
Trailing space handling is inferred, pending an original Windows capture.
The next consumer uses 0x803e80 at 0x40ecbe and temporarily edits bytes
at 0x40edd4 and 0x40ee33. See the isolated renderer comparison below.

The x-major scan at 0x40310a–0x403339 handles two lists. Both counts
reset. Only the first list's x array and the indoor x and frame arrays
are initialized at 0x4030cf, to −1, −1 and zero respectively. Inactive
slots in the other arrays retain prior contents.

- On terrain 3, tile 162 changes the overlay word to 255. Dword x/y
  arrays at 0xa236b0 and 0xa23840 receive the cell, with count 0xa236a0
  and frame array 0xa23510. Seven campaign missions exercise this path.
- Tiles 2485 through 2669 use six patterns read from the installed image
  at file offset 0xab7e8. Width and height words begin at VAs 0x4adbe8
  and 0x4adbf8. Each 72-byte block at 0x4adc08 uses index dy*6+dx.
  Signed pattern word minus tile must equal 330. Even after a match,
  0x403244 advances the pattern, so the next pattern still tests its
  first column. The resulting origin is the cell minus the matched offset.
  The duplicate check compares both origin words. Up to 100 distinct
  origins are stored in word arrays at 0x70d8b0 and 0x70d980, width at
  0x70da50, height at 0x6e5b40 and first pattern word minus 330 at
  0x6e5a70. Count is at 0x6df150. G7, G10 and B9 reach 100.

The caller at 0x40f4f7 invokes 0x40e820 next. Its first file loads
at 0x40e860 and 0x40e873 request GFX/NEWFONT.BIM and GFX/NEWFONT.COL.

## LOGO.BIM and LOGO.COL — verified on a configured RGB565 surface

The menu loader 0x4752b0 (FPO 1104 bytes) requests the files at 0x475423
and 0x475435. For this uncompressed pair, the port reads the installed
bytes. For compressed banks see [VCLZ graphics](#vclz-graphics). At 0x47543d–0x475487,
256 consecutive RGB triples expand to RGB0 at 0x59f470. The conversion
chain 0x494160 → 0x497230 → 0x497fa0 packs words using the display's
channel widths and shifts. With RGB565 the shifts are 11, 5, 0 and the
red and blue inputs each lose one low bit. The following 256 words clear
to zero. The owner's native display format remains unknown.

The menu call at 0x476d3f in 0x476aa0 draws sprite 0 at (0, 6).
0x494170 (FPO 96 bytes, 20 parameter bytes) subtracts 5000 from signed
x when x is at least 5000 and selects the second palette. 0x496b20
(48 bytes, 20 parameter bytes) forwards to 0x499e40 (528 bytes, 20
parameter bytes) with the display object in ECX.

The sprite index selects a little-endian dword offset from bank start.
Two unsigned words at the sprite start give the relative pixel stream
offset and row count. Each row has a word run count and that many word
pairs of absolute horizontal offset and length. Only runs write pixels.
0x499f1b–0x499f69 clips to the surface, rejecting a run starting beyond
638 even though a run starting earlier can reach pixel 639. 0x49a000
advances by the full original length even for skipped runs. The mission panels
and VCLZ compression have separate checks below.

## Opening and credit bitmaps

`source/core/bitmap.cpp` follows 0x497270 into 0x49ab20. It takes 54
header bytes then 640 × 480 BGR triples, regardless of header dimensions.
The first file row is read without stores since the initial y offset is
307200. File rows 1–479 go to surface rows 479–1 in RGB565. The top
row retains its old pixels. Both failed opens and successful loads return
zero. See the [file and retry observations](executable-survey.md).
`check-assets` compares the full surfaces, headers, retry paths and
consumption for all six installed screens plus two retry cases.

## GameText.txt and briefing rendering

The GameText routine at 0x450cb0 (FPO 304 bytes, 80 local bytes, no
parameters) fills 1024 rows at 0x85ef60 with TextError! and a terminator.
Language zero opens DATA/gametext.txt in text mode. The format at 0x4b960c
scans up to a newline. Calls at 0x450d72 and 0x450dbe use 0x49c4e0
(fscanf, 8 fixed parameter bytes). The single character read at 0x450d85
uses 0x49c5c0 (fgetc, 4 parameter bytes). The copy at 0x450d96–0x450db1
includes the terminator and preserves any later bytes from the fallback.
The installed file has 434 nonempty CRLF lines. The alternate Jivtext file
has 430. Reloading it after the default file preserves 31 bytes that
would differ in a new zeroed table. `check-language` compares all rows,
including their unused ends, and all 50 menu records on 18 polls.
`check-map` and `check-startup` repeat their full comparisons with
jivmis.ini. Empty and oversize records remain outside the verified path.

0x40eac4 passes the signed mission number and row 275 at 0x864550 to
sprintf. The port interprets only the installed two-digit decimal format.
The heading starts at y=80, followed by eight lines starting at y=120
with a stride of 20. Campaign G uses x=20 and campaign B uses x=55.

The NEWFONT.COL loop at 0x40e87b reads the middle RGB component v of
each triple. It stores three intensities in green for G or red for B.
The heading uses v, the body uses (v >> 1) + (v >> 2) and the newest
character uses v >> 1. Each palette passes through 0x494160. The crest
uses the RGB conversion at 0x40e9e5. LEGLOG and CHOLOG are drawn at
(516,30) and (518,38) respectively. Each character clears an 80×92 or
76×76 rectangle through the zero-color branch of 0x494850 → 0x497290,
draws the current sprite and increments the index modulo 64.

0x494230 (FPO 784 bytes, 20 parameter bytes) reads signed glyph words
at 0x4d81f8 and advances at 0x4d83f8. The low byte selects a sprite and
the high byte adjusts y. Spaces add eight pixels. Negative entries and
255 are skipped. The first pass offsets the pen by four and selects the
shadow palette via x + 5000. The second subtracts the briefing offset
of two from x and y. Both passes reject glyphs reaching the right or
bottom bound, but advance the pen. The final pen minus four goes to
0xaa2118. A completed line redraws in the heading or body palette, even
when empty. After the last line 0x40eeae tests the crest index and
0x40ef53–0x40ef95 continues drawing until the index wraps.

## VWS1 briefing movies

Verified for Anim/LA, CA, LB and CB.WS1 with the full brightness RGB565 table.
The 0x40e981 branch selects LA for side 0 and CA otherwise, with a 400000-byte
ring and 40000-byte reads. The FPO entry at 0x406620 takes four stack arguments
and ECX as the object. It reads VWS1 followed by five big-endian dwords for
width, height, frame count and two coefficient scales. These clips use 320 by
240, 64 opening or 32 closing frames and scales 2 and 2. The object stores
geometry at +0xd14/18, total and current frames at +0xd1c/20, read and write
positions at +0xd24/28 and the ring pointer at +0xd2c. After a 360000-byte
prefill, 0x407160 refills one chunk when less than 320000 bytes remain.
The write index advances even on a short read.

0x407230 walks 8 by 8 blocks of luma (+0xd30), then pairs of half-resolution
chroma blocks (+0xd34/38). At 0x407460 tag zero keeps the previous block,
1 fills it, 2 through 16 supply a local palette followed by eight packed rows,
and larger tags supply 64 literal bytes. Each row takes ceil(log2(tag)) bytes
in big-endian order with the low bits selecting the leftmost pixel.
0x407e70 advances the ring by one byte.

0x407a50 reconstructs chroma and 0x406b90 reconstructs luma. The four
quadrants supply a base and three signed differences centered at 127.
The table at +0x110 scales horizontal and vertical differences by half the
first scale and diagonal differences by half the second. Its final 256
entries clamp to six bits. Each chroma pair colors four luma pixels.
0x478d30 calls 0x407cd0 to make the 65536 duplicated RGB565 pairs at
0x507498. The top five bits of each six-bit chroma value select a row
of 64 luminance entries. Each pixel appears twice horizontally, with a
black line below. The final call draws before returning false. At 0x40eab7
the caller closes the movie before the heading at 0x40eac4.

The preview assumes the full brightness table from 0x4511c0. The state of
the DirectDraw surface across flips remains unverified.

## Campaign, intro and menu VWS1

0x40e678 supplies a 400000-byte ring and 35000-byte chunk to 0x478f80.
The initial 365000-byte read leaves room for one chunk. At 0x4071aa a
chunk greater than or equal to the space remaining at the write position
branches to 0x4071d7. The first fread fills the tail, and 0x40720c reads
the remainder at offset zero. Short reads preserve old ring bytes. The
intro and ANIM01–15 C/G headers specify 320 by 240 and scales 10 and 16.

Two installed clips terminate early under consecutive 0x4790e0 calls.
ANIM10C stops on call 387 of 400 and ANIM12G on 377 of 400. For example,
ANIM10C has 9371624 payload bytes, ending at ring offset 171624. The
read cursor advances from 170454 to 193426 on the failing call. In the
chroma transform, 0x407b32 and the following checks reject indices
outside 0–767. The error flag at 0x4aeb8c leads to 0x406c48 or 0x406ca8,
which copies the declared length to the frame counter and returns zero
before drawing. The previous surface survives. The caller exits at
0x40e7a3. This result covers regular frame draws. When accumulated
elapsed time exceeds 150 ms, 0x40e77c takes 0x479110 to 0x4070a0,
which advances without drawing. This path invokes both chroma transforms
and increments the frame counter at 0x40713a without inspecting the error
flag. With every update late, both clips reach 400 frames in the original
and port. See the [cinematic loop comparison](qemu-probe.md).

Menu clips Tease1–8 use 160 by 120, scales 10 and 16, capacity 200000
and chunk 20000. At 0x47560d the menu builds the dim color table via
0x478e50. Instructions 0x478e62–76 add two separately shifted values
(Y >> 2) + (Y >> 1) before 0x407cd0. The menu draws four 320 by 240
quadrants at (0,0), (320,0), (0,240) and (320,240) via 0x476b1e,
0x476ba0, 0x476c22 and 0x476ca7. The chroma planes have 60 active rows.
The last block row extends into the allocated padding.

Menu selection verified within the FPO ranges 0x4752b0 and 0x476aa0.
0x475612 takes one CRT draw masked to three bits, then uses consecutive
indices modulo eight for the four slots at 0x59f880. The path table at
0x4c4e90 has stride 80. When a clip ends, the replacement draws once
and increments modulo eight until it differs from all four indices,
including the outgoing one (0x476b34–67 and the next three copies).
The caller processes slots in order. It records the initial index at
0x4c4e80. At 0x4c4e7c it leaves the next sequential index after setup
and the selected index after each replacement. The final frame stays
on the surface while the new clip is opened at frame zero. With seed 9,
the starting zero-based indices are [4,5,6,7]. Update 60 changes slot 1
to index 0. On update 80, slots 0 and 2 take indices 1 and 2. Both new
clips first draw on update 81. See the [menu probe](qemu-probe.md).

## Installed effects and sample loader

Verified inventory for this installation. SFX contains 84 WAV files.
83 are mono RIFF PCM, with the data tag at byte 36 (62 files), 38
(19 files) or 50 (2 files). Lf1.wav starts with FORM and has 8SVX at
offset 8. Of 21 SMP files, 19 have SCRS at offset 76 and a little-endian
dword at offset 16 equal to file size minus 80. Their byte at 31 is
zero. MF.SMP and SD.SMP lack that signature. The original rejects
Lf1.wav, MF.SMP and SD.SMP and decodes all other 102 installed files.
See the [sample comparison](qemu-probe.md).

Observed in disassembly. 0x414bc6 and 0x414bd8 load SFX/opclick.wav
twice via 0x46f9f0 (FPO length 464, one four-byte argument). The file
path calls 0x490196(stream,1) at 0x46fad3. It sets the file callbacks
at 0x4d7c34 through 0x4d7c40, allocates and clears a 64-byte record,
reads 80 bytes and seeks back 80. The comparisons select ASFF at
offset 0 (0x48acb4), .snd at 0 (0x48ad72), WAVE at 8 (0x48fd07)
or SCRS at 76 (0x48ee98), in that order. Otherwise 0x4902e2 returns
zero. The presence of a file alone does not establish a reached path.

Verified for the installed mono samples. The WAVE path at 0x48fd07
rounds the RIFF length up to an even byte count and skips the form tag.
0x48fd8e reads the first 16 format bytes and skips the extension.
0x48fdcc divides data size by block alignment and multiplies by the
channel count. 0x48fdd8 writes pan 32 and volume 64. Flags at +0x26
derive from channels and sample width. Unknown chunks are skipped
and odd lengths consume an additional byte. The loader continues
scanning after data. None of the installed RIFF files has a smpl chunk.

The SCRS entry at 0x48ee98 checks type 1. Dwords at file offsets 16,
20, 24 and 32 become length, loop start, loop end and rate at record
offsets +0x28, +0x2c, +0x30 and +0x34. Volume comes from byte 28.
Pan stays zero. All installed SCRS files have loop end equal to length
and looping disabled. The loader sets flag 2 even when byte 31 is zero.

0x489fda caps volume at 64, bounds loop end and allocates length plus
31 samples for this path. At 0x48a1bf the unsigned conversion adds
128 to each 8-bit sample, then clears the low two flags and sets bit
7 of +0x27. Installed 16-bit WAVE bytes pass through unchanged.
0x48a26d zeroes the extra samples. 0x48a288 stamps SAMP and 56 at
offsets 0 and 4. The port represents the guest pointer at +0x38 with
an owned byte vector. Stereo and streaming remain open. See XM below for loop expansion.

## XM inventory

Verified by reading the installed files. All 31 Anim and 18 SFX modules
begin with the 17 bytes `Extended Module: `. The little-endian word at
58 is 0x0104 and the dword at 60 is 276 in every file. Channel counts
at 68 are 8 (22 files), 10 (4), 12 (11), 14 (5), 16 (6) and 22 (1).
Flags at 74 are always 1. Initial speed at 76 ranges from 4 to 8
and tempo at 78 from 110 to 155.

### XM records and playback state

Verified for the installed set via the memory branch of 0x48ff5e.
0x490101 checks the 17-byte signature and 0x490119 calls 0x48bdd4.
0x48c5ac requires version 1.04. The loader copies 20 title bytes
to 0x5492ad and all 256 order bytes to 0x548d7c. The low byte of
the order count minus one goes to 0x5492cd. At 0x48c615 flags
become (low byte XOR 1) OR 2. Speed and tempo at 0x549319 and
0x54931a also use the low byte.

The pointer table at 0x548e7c holds 1156 patterns across the 49
loads. Each begins with rows minus one and terminates each row with
zero. At 0x48c6cf a zero length read retains previous packed bytes
in the shared scratch buffer. All 14 such patterns follow a nonempty
pattern. 0x48c6fa reads either a field mask or five literal bytes via
0x48cd78. 0x48c75e halves command 8 parameters before remapping
commands 28 and 34 to 8. Command 20 forces note 97 (key off), which
becomes 128. Commands above 15 are then cleared with their parameter.
If both bytes are zero, 0x48cd96 dispatches the volume column by high
nibble. 0x48c814 emits a channel byte with flags 128 for parameter
then command, 64 for instrument then note and 32 for volume minus
16 in range 0–64. It discards empty cells. The maximum emitted
channel plus one becomes the active count at 0x5492d7.

0x48c8ff reads up to 239 instrument header bytes after the size.
The INST record at each 0x548b7c table entry has a 201-byte prefix
and 64 bytes per sample. Offset 37 holds the 96-note sample map.
0x48c9de copies twelve volume points and eight pan points as a word
time and byte value each, starting at offsets 139 and 175. The fade
word at 199 is shifted right twice. The pitch constants are MOV
immediates in 0x48bde0–0x48c528. The loader interpolates from entry
95 plus signed relative note to the entry two places higher with
weight (signed finetune + 128) / 256, truncating the delta.

0x48ccf1 calls 0x489fda on each instrument sample after all headers
for that instrument. The installed samples contain 84319283 source
bytes. 0x48a163 and 0x48a191 accumulate word and byte deltas.
529 samples loop forward and 26 alternate direction. The latter
reserve an extra loop length beyond the usual 31 padding units.
0x48a1f3 replaces the logical length with loop end. The first reverse
copy at 0x48a210 starts at loop end itself. A read there can observe
allocator contents. The probe uses zeroed allocations. The native
allocator state for that byte or word remains unknown.

The FPO entries for 0x46f7f0 and 0x46f800 each span 16 bytes with
four argument bytes. With 0x4c4620 equal to 1 they jump to 0x489648
and 0x4897c1. Starting sets 0x54931c, skips the eight effect slots
and copies the pan bytes at 0x5492d9 (all zero here) to channel
+0x19, setting +0x3a to 255. Stopping clears the playing byte and
those masks. See the XM comparison in `qemu-probe.md`.

Inferred next steps. Trace cinematic loading at 0x40e667 through
0x46f810 (FPO length 480, four argument bytes) before the start at
0x40e6e2. 0x489592 installs 0x489ed2 (returns zero) at 0x549374.
Check that pointer after setup since 0x489def can replace it.

## Unit, building and dependency tables

Verified by `check-tables` on the pinned executable and installed Data
directory. The campaign setup call at 0x4166ce invokes 0x402390
(1872 FPO bytes, 4708 local bytes, no arguments). First it calls
0x4716e0 (784 bytes, 8 locals, no arguments). The executable provides
defaults for 40 building rows of 516 bytes at 0x4bb7b8, 50 unit rows
of 76 bytes at 0x4c0858 and 45 effect rows of 32 bytes at 0x4c1730.

The 2684-byte `stuff.dat` starts with 31 records. Each signed dword
index below 1000 selects a unit. Larger indices select building
index minus 1000. All values occupy four little-endian bytes in the
file. The following offsets are relative to the selected row, in
file order. Only fields marked dword retain the high 16 bits.

| Index | Fields |
|---|---|
| Unit | +12 dword, +28, +22, +24, +36 dword, +40, +10, +16, +26 |
| Building | +12 dword, +28, +32, +8, +16 |

Index -1 at byte 1080 ends this list. The next 1600 bytes go to
0x4b5ee8. The loop at 0x4719b3 triples five dwords from 0x4b5f38
with 32-bit wrap and divides by four toward zero, storing at
0x4b61b8. These five values happen to be present in the file already.
At 0x471380 (304 FPO bytes, no arguments) the signed list at
0x4c4b20 supplies 31 indices for the records at 0x5b4d30, stride 76.
The last index at 0x5b64f0 is 30. The port preserves the guest addresses
as data. Missing `stuff.dat` skips this whole step.

The three text files in the table below fill word matrices. Index
`80 * source + destination` receives one. The loader clears each
12800-byte matrix immediately before opening the file. A failed open
or unknown source returns from 0x402390. Unknown destinations are
ignored. Repeated records accumulate.

| File | Matrix | Destination names |
|---|---|---|
| depend.dat | 0x716d80 | buildings |
| vdepend.dat | 0x8532e0 | units |
| build.dat | 0x7ffef0 | units |

The CRT reads whitespace-delimited tokens with %s. A leading semicolon
skips that token. Split on the first equals sign, then on commas.
Source names come from 23 building strings at 0x4ba688. The 44 unit
strings start at 0x4baa70. Both strides are 20 bytes. The original
compares exactly the input name length, case sensitively, in ascending
index order. For example, `bt_shield` in depend.dat does not match
`bt_sheild` in the executable. Malformed tokens that overrun the
original local buffers are outside the verified cases.

## Mission offset tables

Loads verified by [check-tables](qemu-probe.md#mission-offsets-and-startup-networks).
Consumer behavior inferred from instructions. Each pair below is read X then Y
through 0x408360. File lengths measured in the installed DATA directory
with `wc -c gamedata/DATA/*o?.bin` agree with the word strides.

| Files | X VA | Y VA | Bytes each | Load calls |
|---|---|---|---:|---|
| tox.bin, toy.bin | 0x9e5000 | 0x9e3c00 | 5120 | 0x40f7ff, 0x40f811 |
| w1ox.bin, w1oy.bin | 0x9d93d0 | 0x9de410 | 10240 | 0x40f89a, 0x40f8ac |
| w2ox.bin, w2oy.bin | 0x9d6bd0 | 0x9dbc00 | 10240 | 0x40f935, 0x40f947 |

0x40f7cd and 0x40f7d4 zero both T arrays over 80 rows of 32 words.
0x4273b6–0x4273d4 uses a sign-extended row times 64 bytes and adds
the selected words to SI and BX. 0x436a47–0x436aae selects W1 for
word 0x4b6634 zero and W2 otherwise, with a stride of 64 words.
0x42f668 and 0x42f66f sign-extend W1 values. Preserve mutable storage
for the word decrements at 0x436ce3 and 0x436d04 and increments at
0x436d6c and 0x436d8d. For a file-only probe, a nonzero dword at
0x4b5658 skips the progress draws between pairs at 0x40f820 and
0x40f8bb. With short reads, the remaining T bytes are zero while
the remaining W bytes retain their previous values. Oversized writes
and the drive fallback at 0x40838a are outside this comparison.

Immediately before the clears, 0x40f743–0x40f797 writes 256 bytes
at 0x9d5ef0. Index zero maps to zero. For each other index, divide
255 minus the index by ten, truncate, clamp to at least two and add
116 if the result exceeds 15. All entries match the original.

## Startup neural network tables

Verified for the installed data in check-tables. No FPO entries start
at 0x477c00, 0x477f10 or 0x477dd0. Calls at 0x45107f and 0x45108e
pass index zero with DATA/nuc and index one with DATA/num. 0x550cbc
retains the latter index. The two v.dat files supply seven fields
to fscanf at 0x477fc8. The dword arrays in order start at 0x550c90,
0x550dc0, 0x550e40, 0x550d90, 0x550d60, 0x5921e0 and 0x5921b0.
The fourth and fifth fields are floats. Like the weights at 0x477ce3,
they pass through single precision, multiplication by the double
65536 at 0x4aa3c8 and truncation toward zero by 0x49cae0 (FLDCW
at 0x49caf6, FISTP at 0x49caf9). The sixth field plus two controls
the width reads at 0x478028. Trailing training data goes unread.

| Index | Widths at 0x550cc0 + 16 × index | Weights read | Allocated node dwords |
|---|---|---:|---:|
| 0 | 88, 88, 88 | 15664 | 268 |
| 1 | 256, 64, 128 | 24768 | 452 |

0x477dd0 appends a zero width. Each connection uses (source width + 1)
times destination width dwords. Each node layer reserves width + 1
dwords. Both allocations get one extra dword. The pointer tables
at 0x552130 and 0x592210 have strides 12 and 16 bytes respectively.
0x477ee4 sets the last node of each non-output layer to 0x10000.
Missing w.dat leaves the zeroed weights intact. Both calls read
262144 bytes of exptab.bin at 0x477d6f into 0x5521b0. Only installed
layer counts, well-formed numeric fields and a full exponent table
are supported. Evaluation remains unverified.

## Terrain palettes and XFD

Verified in [check-mission-palette](qemu-probe.md#mission-palette).
The fresh mission path formats GFX/pal%d.col at 0x410037 with
signed terrain + 1. For terrain 2 and mission number 3, 9 or 12
it overwrites the name with pal1.col at 0x410073. The same test
at 0x41008d selects the argument of 0x4970f0, which separately
reads remap.col and the selected COL for an active surface.
The first COL allocation at 0x66cd44 survives either way.

0x496ea0 copies the 768 source bytes into banks 0 and 8 at
0x549688. Banks 1–7 and 9–15 each use zero-based RGB triples
6, 5, 2, 3, 0, 1, 4 from 0x549380 in that order. The first
group replaces a color only when blue exceeds red + 6, using
blue as intensity (0x496d49). The second replaces it only
when red exceeds green + blue + 6, using red (0x496e08).
Multiply each selected remap channel by intensity, divide
by 32 truncating toward zero, then clamp to 0–63. Other
colors retain all three source bytes.

0x497ec0 packs 4096 words according to the surface shifts and
widths. The verified configuration is RGB565. The second loop
at 0x497f56 forms 65536 dwords from bank zero, with the outer
index in the high word and the inner index in the low word.

0x493b60 splits the original COL into 256-byte red, green and
blue planes at 0xaa2690, 0xaa2580 and 0xaa2470, forcing entry
zero to black. At 0xaa2260 it stores each (index − 128) squared
as a word. With word 0x4d7df0 clear it allocates 65536 bytes
(0x4d7dec and 0xaa2684) then 262144 bytes (0xaa210c). Further
calls reuse both buffers. At 0x41014f the caller keeps the latter
pointer at 0x6688f4. The file loaded there via 0x408360 is
pal%d.xfd using terrain + 1 even when the COL was overridden.
The installed XFD files are 262144 bytes each. Their subsequent
use remains unverified.

## Terrain BIM banks

Verified with [check-tiles](qemu-probe.md#terrain-banks) through
the file boundary. At 0x410206 a positive terrain selects
GFX/tiles%d.bim using the terrain itself. Zero selects GFX/tiles.bim.
0x4102cd stores the final little-endian dword at 0x835030. This
is the inclusive high index. The bank pointer lives at 0x859520.
0x410360 sets 0x6cc850 to one. Terrain 3 loads gtroop.bim,
btroop.bim and btroopsh.bim in order at 0x410379, 0x41038b and
0x41039d, then sets 0x6cc850 to two.

The res profile read at 0x450f60 writes dword 0x5474a4. Zero
returns the bank unchanged at 0x40874c. For nonzero res, the
464-byte FPO routine 0x408730 takes one four-byte pointer. Its
first pass at 0x40876c computes a size without storing it. Its
second pass skips consecutive equal dword offsets at 0x4087de.
Each offset leads to two unsigned word dimensions then contiguous
palette indices. The routine halves both dimensions in place.
It consumes horizontal pairs, writing only when the remaining
row count is odd. It averages the two original COL colors per
channel with integer truncation and indexes XFD by
`(red * 64 + green) * 64 + blue`. Output starts at the original
pixel address. Offsets and unused tails survive.

| Bank | File bytes | High index | Distinct offsets |
|---|---:|---:|---:|
| TILES.BIM | 2774752 | 4388 | 2665 |
| TILES1.BIM | 2729520 | 4388 | 2621 |
| TILES2.BIM | 2767556 | 4388 | 2659 |
| TILES3.BIM | 1276688 | 1399 | 1231 |

All installed dimensions are 32 by 32 except the last shared
offset of TILES2.BIM. Entries 4357–4388 point to byte 2749980.
Four 0x23 bytes there give width and height 8995. With res=1
the first selected row consumes 8996 bytes. The next row skips
8996 bytes. The next attempted pair starts at 2767976, beyond
the allocation. The port reports 0x408835 without a supplied tail.
With a controlled 96 MiB arena both sides complete the conversion,
consuming through bank offset 83,669,003 and writing through 22,981,987.
Native adjacent memory remains unknown. The
installed res=0 setting bypasses conversion.

## Panel sprite banks

Verified on the installed panel banks. At nonzero resolution 0x408480
(688 bytes in FPO, one pointer argument) walks the offset table through
the signed trailing dword inclusive. Each sprite starts with a word
offset to the pixels and a word height. Each row has a word run count
and pairs of words for x and length. Descriptor and pixel writes start
at their original positions and advance independently. Skipped rows
still consume their pixels. Keep rows with an odd number of rows left
including the current one. The stored height halves with truncation
except that one stays one. Halve x with truncation. Copy a single
pixel literally. For longer runs pair adjacent indices and repeat the
last for odd lengths. With 0x4aebe8 set to one use the same averaged
palette components and XFD lookup as the terrain reducer. Unwritten
tails remain intact. Zero-length runs are unverified.

## VCLZ graphics

Verified for SPIDER.BIM by `check-panels`. The 0x4081a0 loader
(448 FPO bytes, one pointer) tests 0x4dabc0 for the four ASCII
bytes VCLZ at 0x408234–0x408251. It reads the little-endian output
size with CRT fread at 0x408262. This is the size used for allocation
and 0xa133c0. 0x408339 sets destination 0x5a78e4 and CRT stream
0x5a38d4 for 0x475120 (400 FPO bytes, no stack arguments).

0x475132–0x47513b fills the first 4078 dictionary bytes at 0x5abd00
with spaces. The last 18 are retained. Start writing at index 4078.
Read flags low bit first, reloading after eight tokens via the
0xff00 sentinel at 0x47518b. One copies a literal. Zero reads two
bytes a and b. The index is a + ((b AND 240) << 4), the length is
(b AND 15) + 3 because 0x475293 branches on less than or equal.
Read and write the ring one byte at a time with mask 4095, allowing
overlap. The original stops on CRT EOF (0x49dd00 refill), advancing
0x5a78e4 for every byte. The port rejects output sizes inconsistent
with the header. Malformed files and other compressed banks remain
unverified.

## Mission shade tables

Verified with the installed terrain 0 and 3 palettes in `check-loading`.
0x493c70 and 0x493c00 both occupy 112 FPO bytes, with four and
sixteen argument bytes respectively. They read the split planes
prepared by 0x493b60 and the XFD pointer at 0xaa210c. The COL
argument is unused. For the 256 bytes at 0xaa2120, sign-extend
each RGB byte to a dword. Shifts right are logical. Compute
`h = (r >> 3) + (r >> 1)` then read XFD at
`(h << 12) + ((g & ~1) << 5) + (b >> 1) + 65 * (h >> 3)`.
0x494920, 0x494930 and 0x494940 each return immediately.

0x414dc8 starts at level 64 and works down through zero. For
each of 256 entries, multiply each sign-extended channel by
the level, divide the low dword by 64 as unsigned and mask to
six bits. Index XFD with red at bit 12, green at bit 6 and blue
at bit 0. The output is 65 consecutive 256-byte rows starting
at 0x7568d0, with the darkest row at the lowest address.

## Campaign AI placement files

Verified for the installed map scripts. Inside 0x403350 (FPO size
6640, four argument bytes), 0x4040f8 requires one player and mode
zero. The code clears word 0x8349f0 and formats `DATA\%cmaps%d.ai`
with G for side zero or B otherwise and signed word 0x6cdf10.
0x40415c opens in binary mode. Failure reaches 0x405060. The
0x404191 fscanf loop reads whitespace-separated tokens until EOF,
splits at the first equals sign and compares three prefix bytes.
The first letter becomes b or v for the subsequent case-sensitive
strncmp using the key length. The first matching 20-byte entry wins
among 23 buildings at 0x4ba688 or 44 vehicles at 0x4baa70.
Unrecognized names skip the call. The value is hexadecimal.
Bits 8–15 give X and bits 0–7 give Y.

| Prefix | Call | Team | Balance credited before the call |
| --- | --- | --- | --- |
| bt_ | 0x404354 | 2 | team 2 gets 200000 |
| yt_ | 0x40443f | 1 | team 1 gets 200000 |
| dt_ | 0x404521 | 1 | team 1 gets 20000 |
| vt_ | 0x404619 | 2 | team 2 gets 200000 |
| pt_ | 0x40470b | local word 0x668ccc | local gets 200000 |
| xt_ | 0x404801 | 92 | team 2 gets 200000 |
| ft_ | 0x4048f1 | 99 | team 2 gets 200000 |

Buildings use tile coordinates. Word 0x4adb30 brackets placement.
Only bt_ checks for duplicates after writing the balance. Scan
through signed word 0x83a402 inclusive, testing active dword +0,
type +4, X +24 and Y +28 regardless of owner. ESP+0x54 counts
bt_ calls even if the callee rejects them. Unit calls use tile
centers (32 times the coordinate plus 16), zero cost and bits
16–23 in the high byte of the type. 0x40490a closes the stream.
See [AI comparisons](qemu-probe.md#campaign-ai-dispatch). Malformed
tokens and the separate GMISS files are outside this comparison.

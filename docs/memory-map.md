# Executable map

All addresses are VAs for the SHA-256 in [the manifest](target-manifest.md).
Use `python3 scripts/fpo_functions.py --csv` for bounds and
`objdump -d --start-address=0x49c530 --stop-address=0x49c56a gamedata/legion.exe`
for the CRT pair. Resolve indirect calls with `python3 scripts/pe_info.py gamedata/legion.exe`.

See the [executable survey](executable-survey.md) for the FPO coverage,
library boundaries, window timers, network imports and global data index.
The [save layout](save-format.md) records the ordered state spans and
their read and write sites. The [G11 run](live-loop-plan.md) identifies
what a continuous mission start reaches with a working display.

## Verified by QEMU

| VA | FPO length / parameter bytes | Effect |
|---|---|---|
| 0x49c530 | 10 / 4 | srand stores the stack argument at 0x4d97f0 |
| 0x49c540 | 42 / 0 | rand loads and updates that same unsigned dword, initially 1 |

From 0x49c545 the LEAs multiply by 5, 25, 26 and 209 relative to the
initial value. The shift and subtraction at 0x49c550–53 give 53503 times
the input. The final LEA adds the input, four times that intermediate
and 0x269ec3. Store the low 32 bits at 0x49c55c before masking with
0x7fff0000 and shifting right 16. See [the differential](qemu-probe.md).

The block at 0x450dee inside 0x450de0 (2480 bytes, four parameter bytes)
calls GetTickCount through 0xac451c and seeds at 0x450df5. The other
seed call at 0x440482 takes EAX from 0x49c690. Its runtime input is unknown.

## Table random generators

Verified in [check-tables](qemu-probe.md#table-random-generators).
The five routines at 0x40c9e0–0x40cab7 lack FPO entries. Each reads
one dword argument. At 0x40c9e7 the seed is masked with 0x3ff and
the result is written to both dword cursors. Each draw reads one
of the 1024 little-endian dwords at 0x4afc00, then advances its own
cursor modulo 1024. The CRT state at 0x4d97f0 stays unchanged.

| Cursor | Bitwise AND | Unsigned remainder |
|---|---|---|
| 0x90a27c | 0x40ca00 | 0x40ca30 |
| 0x9d49c0 | 0x40ca60 | 0x40ca90 |

At 0x40ca69 ECX increments before the load, but the base at 0x40ca6a
is 0x4afbfc, four bytes earlier. Both mask routines use the old
index. Both remainder routines clear EDX before DIV (0x40ca41 and
0x40caa5). The probe uses nonzero divisors. A zero divisor in the
port reports the fault sites and leaves the cursor unchanged.

The probe also verifies the bytes of two 256-entry signed dword
tables at 0x4b9e88 and 0x4ba288. Their identification as 16.16 sine
and cosine is inferred from the values and indexed reads. Sine at
index 64 is 65535 while cosine at zero is 65536. The loader keeps
both installed tables exactly.

Inferred from callers. At 0x450de6 the game seeds both cursors with
zero before reading the tick count. At 0x415611–0x415620 it sets
both from the low ten bits of 0x834f84. The code at 0x419089–0x4190b6
saves and restores the two cursors independently around 0x447d80.
The names main and effects describe observed uses of the cursors.
The complete sequences of draws in a live mission are still unknown.

## Inferred from instructions

- CRT entry 0x49e370 calls GetModuleHandleA at 0x49e4a1 and passes the
  result to WinMain at 0x494b50 via 0x49e4a8. WinMain lacks an FPO start record.
- Both class registration paths store 0x495160 at 0x494e72 and 0x494f75
  before RegisterClassA at 0x494ea6 and 0x494fca. This window procedure
  has a 32-byte FPO range with 16 parameter bytes.
- timeSetEvent calls at 0x486d2c and 0x486e9c pass callbacks 0x486294
  and 0x4864f7 respectively. Their relationship to simulation timing is unknown.

## Map loading

See [the table addresses and lengths](data-formats.md). FPO and call
sites in 0x408360 identify the following CRT functions by inference.

| VA | Length | Argument bytes | Function |
|---|---:|---:|---|
| 0x49c410 | 21 | 8 | fopen |
| 0x49c330 | 112 | 4 | fclose |
| 0x49cc70 | 923 | 8 | stat |
| 0x49c980 | 328 | 16 | fread |
| 0x49c430 | 103 | 8 fixed | sprintf |

## Menu controls after the movie pass

Inferred from disassembly. The FPO entry 0x4752b0 initializes 50 records
at 0x592bb0. The two LEAs at 0x4752d3 and 0x4752d8 followed by SHL 6
give a 960-byte stride. The loop sets the 16-bit type to -1 and clears
words at +0x12, +0x24 and +0x26 and a parallel dword at 0x5926d0[i].
0x4758b0 (28 argument bytes) writes the type and identifier at +0 and
+2, four words at +4 through +10 and the same dword at +12 and +40.
0x476aa0 calls 0x476160 with each active identifier before the movie
updates. The lookup at 0x476180 compares identifiers even for inactive
slots. A match writes 2 to the first matching redraw counter (0x4761ea).
A missing identifier takes the same branch as -1 and recursively requests
a redraw by identifier for every active record at 0x4761ca. Test duplicate
identifiers and stale matches before assuming that all counters change.

At 0x476d29 the menu calls 0x476200 before drawing logo sprite 6.
0x4762b4 skips type -1 and 0x4762c2 skips zero redraw counters.
0x4762d0 decrements the counter at +0x24 before dispatch. The table
at 0x476a80 maps types 0–7 to 0x476303, 0x4764b7, 0x4762f4,
0x476624, 0x476705, 0x4767db, 0x476934 and 0x476303, respectively.
The default is 0x4762f4. The type 0 and type 5 paths are now verified by `check-menu`.

0x4758b0 uppercases the caller's label unless the initial character is
one of [ ] or a backslash. It copies 255 bytes with strncpy, measures
centered labels with 0x4941f0, and splits at vertical bars up to the
penultimate character. The list offsets start at +0x22c and +0x3bc
holds the count. Enabling uses +0x10, hovering +0x12 and the current
value +0x14. A row is hit at its left and top edges, excluding its
right and bottom edges. The last enabled hit wins. The editor stores
its row at 0x4c4e78, position at 0x4c5aa8, old scan at 0x4e6f20,
and a dash in the inline text at +0x2c. See [slot selection](save-format.md#slot-selection-and-mission-flow).

0x476aa0 calls 0x450bf0 and 0x494060 before marking controls. The
four movie updates precede 0x476200 and 0x494170. Mouse samples and
0x493f20 precede hit testing and edits. 0x493f20 clears the active
back lock at 0x49404b, so the following 0x494060 takes a new lock
without another primary unlock. 0x498050 draws the clipped outline and
rounds the interior start to even coordinates for the RGB565 blend at
0x4982f0. Its level is 2. 0x498500 draws the blinking editor cursor.

## Cinematic clock and input

Verified with scripted timeGetTime values and a synthetic WM_KEYDOWN.
0x40e6ec samples through IAT 0xac4658. Each 0x406280 pump (96 FPO
bytes) makes six PeekMessageA calls via 0xac45fc. It translates and
dispatches each available message, repeating the batch if 0x507364 is
1. The probe exercises the active path with this dword clear.
0x495160 forwards to 0x4052a0 then 0x4052c0 (FPO lengths 32, 32 and
3184, each with 16 argument bytes). For message 0x100, 0x405747 extracts
the scan code from bits 16–23 of lParam. Bit 24 selects the extended
table. A nonextended Escape reaches 0x40575f and sets the word at
0x71b3e0 + 2 to 1. The corresponding clear at 0x405795 and post-movie
clear at 0x40e80d are inferred from disassembly.

At 0x40e6f6 the outer pump precedes a clock read and input check.
While accumulated time is below 100 ms, 0x40e72c pumps again and checks
Escape **before** reading time. Both checks require EBX > 4. The code
takes the absolute value of each signed 32-bit difference, accumulating
with wraparound in EDI. At 0x40e77a a signed JLE selects a normal draw
up to and including 150 ms. A later frame uses 0x479110 (48 FPO bytes,
16 parameter bytes) to call 0x4070a0 (192 bytes, 12 parameter bytes)
without a flip. A normal draw calls 0x494060 even when 0x4790e0 returns
false. Both paths subtract 100 and increment EBX before checking the
return value. The separate audio trace is described below.

## Cinematic audio

Verified with the loose-file adapters and successful stereo waveOut
calls described in `qemu-probe.md`. At 0x40e608 failure to open the
XM clears the local presence flag. 0x494dc8 stores the low word of
[debug] UseSound (default 1) at 0x4d85a0. At 0x40e62b the enabled
case stops the device and requests zero music volume. 0x40e667 calls
0x46f810 (FPO size 480, four argument bytes). Its loose-file branch
calls 0x48ff5e with flag 1 at 0x46f937. The alternate archive branch
at 0x46f9ac remains inferred. 0x4896f2 restores music level 128.
The caller sets the loaded word at 0x4b95ec before WS1 setup.

At 0x40e6b2 the rate and mode go to 0x46f5d0. 0x40e6c4 sets music
volume at speed zero and 0x40e6d2 copies the low byte to 0x5492cf.
0x40e6e2 starts slot zero via 0x46f7f0 before reading the video clock.
Timer callback 0x4864f7 reads the playback byte position independently
of the multimedia timer. The music pass advances the tracker, then
0x488fb5 reads the existing PCM during the effects pass while the
playing byte at 0x54931c is one. F00 can clear that byte before EOF.

0x40e7d3 requests a ramp to zero with step one. Sleep(1000) precedes
0x46f800 at 0x40e7e8. 0x46fbc0 (FPO size 112, four argument bytes)
stops channels again, waits 1100 ms, closes the device at 0x46fbde
and waits another 1100 ms. 0x490c2b releases patterns, samples and
instruments and clears 0x5492d7. 0x40e804 clears the loaded word.
The test starts with no loose effects and a closed device. Native
timer jitter and callbacks during another track's teardown are unknown.

## Mixer volume ramps

Verified by `check-mixer`. The three bytes starting at 0x5492cf hold
the current level, step and target for music. The second triple at
0x5492d2 controls effects. 0x489d51 and 0x489da0 reject a level
above 128 with status 16. A target equal to current leaves an existing
ramp untouched. For a change the setter stores a positive or negated
speed byte, directly writing current at zero speed. 0x4882bf compares
the remaining distance with the step using unsigned JB while rising
and signed JG while falling. It saves the actual increment as the next
step before halving the two currents for the channel loop at 0x48833d.

## Mixer gain and sample dispatch

Verified by [check-mixer](qemu-probe.md) for the tested combinations.
The linked assembly routines lack individual FPO entries. 0x489d51
and 0x489da0 each read two low bytes from four-byte argument slots and
return via the saved EAX in PUSHAD. The volume triples described above
feed 0x4882bf via 0x4886aa. For the 80-byte records at 0x54777c,
+0x4c selects the group and +0x35 receives the halved current level.

0x4895f6 calls 0x4886b6. This builds two 65 by 256 dword tables at
[0x549350] and +0x10400 from words at 0x4c7a5a (file 0xc565a).
The first uses signed high bytes and the second unsigned low bytes.
At +0x20800 the clipping table contains a 512-byte ADC ramp between
two 3840-byte fills. At +0x22800 the interpolation table uses signed
multiplication at 0x48875d with coefficients at 0x4c7aec. Each output
pair sums to the original byte modulo 256.

The dispatch sites mask +0x1a with +0x39 and +0x3a, bypassing zero.
Three successive byte lookups combine +0x35, the masked level, +0x3d
and +0x4b. Only 0x488a13 applies the +0x49 pan envelope to +0x19.
The two volume bytes in BX give a signed difference times 1024 for
the ECX table displacement. Flag bits 0, 1 and 2 come from +0x24
bit 2, the interpolation check and +0x19 bit 7 respectively.

Inferred CPU selection. At 0x48947f CPUID leaf 1 EDX bit 23 selects MMX
at 0x549366. 0x4895e5 masks the output mode with 0x85 and sets bit 1.
0x488847 installs the routine at [0x549340] and stores its output
converter at 0x54935c, used by 0x488e89. 0x491cb5 selects scalar mono
(0x490d90) or stereo (0x4910c2). On MMX stereo, 0x4888ae invokes
0x4928a3 to replace them with 0x446 bytes from 0x4921a0 followed by
0x187 bytes from 0x49271c. It then sets bits 0 and 6 and clears bit 1
of 0x549367. The probes exercise both selector values.

For the output conversion at 0x488e5a, BP reads the frame count word
at 0x549330. EBP doubles for stereo. AL takes the output mode from
0x547751. EDX takes the clipping pointer at 0x549360, ESI the accumulator
at 0x549338 and EDI the destination at 0x547772. In the MMX converter,
output bit 1 branches to a direct word copy at 0x4927b3, including a
scalar tail at 0x4927d6. The caller at 0x488e8f caps each block at 4096
frames. Verified for MMX stereo in the [PCM comparison](qemu-probe.md).

## Scalar mixer

Verified in [the scalar comparisons](qemu-probe.md#scalar-mixer-comparison).
These linked assembly routines have no separate FPO rows. The
copy lengths at 0x491ccf, 0x491d73, 0x49200d and 0x492030 delimit
the mono, stereo, conversion and delay routines. At 0x488847
the scalar selector keeps bit 1 of 0x549367 set even for byte
output. 0x4888d4 initializes each dword lane to 0x10000000.
The mixer adds modulo 2^32.

- At 0x490d95 ADD BL into BH then RCR BH averages the two
  unsigned gains including carry. Mono ignores the inversion bit.
- Stereo indexes the right table with BH. At 0x488aa2 MOVSX
  sign-extends the byte difference between left and right.
  ECX points that many 1024-byte rows from the base. The left
  load at 0x491101 adds BH rows to ECX. In BGM11 block 533
  left 251 and right 26 select row -5. The 128 preceding rows
  in the QEMU fixture are zero. Native contents are unknown.
  The core requires these bytes from the caller for negative rows.
- With flag 1, high and low sample bytes index separate dword
  tables. Both 0x490fbd and 0x491676 bypass interpolation.
  For byte samples with flag 2, use DH bits 4–7 as the row at
  +0x22800. Sum the even byte for the current sample and the
  odd byte for its successor, wrapping at eight bits. ADD DL
  into DH and ADC EBP into ESI advance the source. Flag 4
  subtracts the right contribution in stereo.
- The converter at 0x491b80 indexes the clipping table with
  the upper word. For word PCM, 0x491c06 shifts the accumulator
  by nine and replaces only AH with the clipped byte. On effects
  readback 0x4890fd subtracts 128 even for signed byte output,
  then shifts by 17. 0x4892ec sign-extends words and shifts by nine.

At 0x4871da the scalar delay installer 0x492020 patches the
six offsets and gain rows in the copy of 0x4919ef. Each gain
uses the same signed high and unsigned low tables as wide
samples. Shift the tap sum by eight and saturate to a signed
word. Scale the old history bits 8–23 and the new word, then
sum both results into the history dword at 0x4c7c1e. Add that
history once per output lane. Feedback includes each effect
lane and the history once, excluding music. Shift by eight,
saturate, apply the feedback gain, shift by eight again and
write the ring word at 0x4c7c22. See the MMX delay section
for the shared 0x487116 setup.

## MMX stereo accumulation

Verified for synthetic channel states. 0x4921a0 reads flags from AL,
left and right gain bytes from BX, frame count from the high word of
EDX, initial phase from DH, step from EBP and DL, and the sample index
from ESI. EDI points into the stereo accumulator. Bit 2 negates the
right gain before unpacking and signed saturating doubling. Bit 0
selects signed 16-bit samples at twice the index (0x4923f5). The byte
path at 0x49222c loads AH, leaving the initial flags in AL for the
first sample only. ADD DL to DH and ADC EBP to ESI advance the source.

Bit 1 enables interpolation. The weights for adjacent samples are
(255 - phase) * 128 and phase * 128. In the second lane, 0x4921bc
overwrites BH after the first shift while BL retains bit 7 for odd
initial phases. The following shift gives an extra 64 on the current
sample weight. This affects only the paired frames of the unrolled
eight-frame loop. An initial frame at destination address 4 modulo 8
and the tail use the first lane. With interpolation disabled the
weights are 32767 and 0. PMADDWD, PSRAD 15, PACKSSDW, PMULHW and
PADDSW determine the signed shifts and saturation order.

At 0x4888d4 the game clears the block and visits channels in reverse
order. 0x488982 excludes disabled channels and nonzero group dwords.
At +8, +12 and +16 the records store loop start, end and cursor in
sample units. Phase is at +0x15 and the 8.8 step at +0x17. The divide
at 0x4889e1 omits phase and adds one frame before limiting to the
remaining segment. Bit 4 of +0x24 extends the limit by the loop size.
At 0x488afa reaching the end clears +0x39. Bit 3 enables wrapping
and restores 255 to +0x39. Bit 4 adds the loop size to the overshoot
and subtracts twice that size once if needed. This uses a pre-expanded
sample region. The port expects the caller to supply that data.

Verified without a module. At 0x488940 a zero tick remainder at 0x549324
calls 0x48848a and reloads the word from 0x549326. The tick increments
0x54932c. If 0x54931c differs from 1, control jumps directly to
0x4886a0. With music active, bit 1 at 0x54931e selects the row
handler. Installed XM modules use 0x48754b. The other branch at
0x4884ab includes the callback at 0x549374 and handler 0x4872c7.
Both paths reach 0x48781b, 0x488062, 0x4882bf and 0x488358.

## Effects pass and delay

Verified for MMX stereo with synthetic voices. The calls at 0x48643c and
0x486643 lead to 0x488efa, which splits at 2048 frames. It calls 0x488b8f, then
[0x549348] and the same 0x488e5a converter. At 0x488bea, 0x488fb5
reads back the existing output into the accumulator if 0x54931c is 1.
The byte path at 0x48900d subtracts 128 before shifting left eight.
0x488bef saves the remaining tick word and 0x488e52 restores it.
0x488c66 checks for RET at the effects callback entry. Otherwise the
destination advances by 0x4000. At 0x488c7e the loop selects nonzero
channel groups, opposite to the music pass. The nonzero group uses 0x488d02
without the pan envelope. Each block begins with the same remaining
tick length. At zero it reloads 0x549326 without running the tracker.
The segment offset affects MMX destination alignment.

0x487116 with a null argument installs RET. With settings, 0x48713d
computes six delays in frames by multiplying milliseconds by the rate
at 0x549320 and dividing by 1000. It converts tap percentages and
feedback to units of 1/64. At 0x487177 the filter coefficient is
128 times the input at +12 divided by rate. 0x4928d5 patches the
MMX callback from 0x4925e6. It sums six delayed samples, shifts by six
and saturates before combining with the previous filtered word.
0x4926da adds the filtered value to each effect channel with saturation.
0x4926e0 then adds the music buffer with a second saturation. Feedback
combines the filtered left value with the unfiltered right value,
saturates and scales before writing the 32768-word ring at 0x4c7c22.
The position and duplicated filter history are at 0x4c7c1a and
0x4c7c1e. Whether normal game startup enables the optional callback
is unknown. 0x4866f2 initially installs RET.

## Effect playback

Verified for automatic allocation with the installed Opclick.wav and
OK.SMP in the controlled MMX probe. Direct channel selection and
protected slots are inferred from disassembly. 0x414bc6 and 0x414bd8
load the menu sound through 0x46f9f0. 0x46f500 requests eight channels at
0x46f53b and stores the result of 0x489e82 at 0x4c462c. Success
returns 1 and fills +0x3a of each effect channel with 255.
0x40d5e0 and 0x40d5f9 pass the same sample pointer from 0x4b95f0,
channel 0 and volume 64 to 0x46f780 (FPO length 112, 20 argument
bytes). The two rates are 22000 and 21200, with pan 0 and 64.
The wrapper maps requested channel to base plus channel minus 1
and uses zero above base plus 6. 0x489a5b takes six dwords. A zero
channel searches the effect slots for an inactive voice or the
smallest unsigned +0x4c below 0xfffffffe. For a normal sample it
stores the tick counter at +0x4c. Check this counter before expecting
audible output, since zero selects the music pass. 0x489b43 divides
rate by 0x549320, then 0x489b51 uses the remainder for the fractional
word. Volume clamps unsigned, pan clamps signed. The sample pointer
becomes a sample index by shifting right once for 16-bit sources.

Verified for first-attempt stereo success. 0x46f5d0 calls 0x4893b0 for the requested rate
then 0x486a1f for device setup with latency 250. At 0x4893cf–dd the
unsigned accepted range is 4000 through 48000. 0x486a6a initializes
a candidate of 88200. At 0x486a88 the loop halves it until the request
is at least candidate minus floor(candidate / 4). The installed 44000
request therefore selects 44100 at 0x486aa7 before device fallback.
The probe reads 44100 at 0x549320, format 3 at 0x547751, zero frames
left at 0x549324 and 459 frames per tick at 0x549326. The two steps
at +0x17 are 0x007f and 0x007b. Starting at tick 1 with the default
master levels gives 64 at +0x35 on both voices. See the
[waveOut fallback comparison](#waveout-format-fallback). The time of
the first real menu tick remains unknown.

## waveOut timer without a module

Verified in the MMX mode 3 probe. Within 0x450de0 (FPO size 2480,
four argument bytes), 0x450eab–0x450f1d reads musicvol and soundvol
as words at 0x507368 and 0x54749c, mixrate and mixtype as dwords
at 0x507470 and 0x547498. The defaults pushed are 64, 128, 22050
and 1. The installed values are 64, 64, 44000 and 3. At 0x414c94
the game passes rate and mode to 0x46f5d0 (FPO size 80, eight argument
bytes), then copies the low bytes of both levels to the current
ramp bytes and calls 0x489d51 with speed zero.

0x486dd9 sets the ring length to one second in bytes. At 0x486e79
both cursors start at the latency in bytes modulo that length.
0x486e98 halves 250 ms for the timer. On a successful byte position
query at 0x48653c, 0x48656f aligns the position down to a frame.
The margin is floor(bytes per second × 2048 / 11025). 0x486578
subtracts the margin in unsigned 32-bit arithmetic before dividing
by ring length. At position 22051 the 44100 Hz music cursor becomes
145776. The effects cursor adds the margin and latency, wraps and
aligns down to 98916. Each pass handles the tail before the head.
0x54773c tracks music and 0x547738 tracks effects.

Even with no XM loaded, 0x488e8f calls 0x48848a at tick boundaries.
Installed nonstreaming effects have no channel commands at +0x27/28
and +0x25 is 128, skipping instrument updates. 0x4882bf applies the
master level before 0x488efa runs. With levels 21 and 117 an unused
slot starts at 10 and changes to 58 on the tick following a click.
A click at tick zero enters the music pass because +0x4c is zero.
The no-module effects pass skips readback at 0x488fb5.

## Active XM tracker

Verified under the conditions in the tracker comparison. The installed
XM flags byte is 2. At 0x48849e the branch goes to 0x48859d. The nine
bytes at 0x549284 are row, row mask, tempo, speed, order, delay, last
row, countdown and row increment. The loader initializes order and row
to 255, mask to zero and countdown and increment to one. On countdown
expiry the player reloads speed before decrementing the delay byte
and testing its sign. A zero masked row difference requests an order
change. 0x488613 restores initial speed and tempo at song start and
on repeat. 0x488641 divides five times the output rate by twice the
tempo to obtain frames per tick. 0x488684 fetches the pattern pointer,
consumes its last-row byte and stores the next address at 0x54927c.

0x48754b first clears command and parameter at channel +39 and +40
(decimal offsets), restores the base period and recalculates the sample
increment. At 0x4875c1 it consumes tagged entries through the row's
zero byte, offsetting channel numbers by the effect count. Instrument
and note numbers are decremented separately. Note 127 after decrement
releases the voice. 0x4871f4 computes 0x7800 minus 256 times the note.
0x487256 uses the quotient and remainder of period divided by 3072.
The shifted sample rate is divided by the word at 0x4c739a indexed by
the remainder rounded to quarters (SHR then ADC). Division by the
output rate supplies the integer step and a second division supplies
the fractional word. Only its high byte enters the mixer.

0x48781b visits channels in ascending order. Command and extended
command jump tables are at 0x4c7148 and 0x4c7188. Bxx at 0x487c02
writes order minus one and clears the row mask. The old pattern
pointer remains live until the next row. F00 at 0x487cb5 clears
the playing flag. 0x488062 advances the instrument envelopes with
signed word division and adds the increment on the point tick itself.
The volume and pan paths use independent point indices and times.
A pan point beyond the eighth can address the fade word and inline
sample header because 0x48819e indexes by three without a capacity
check. 0x4882bf applies the master levels after envelope processing.

**Heap-dependent volume.** BGM10 order 0 row 67 selects an empty
instrument. 0x4876b8 checks the sample count before triggering a note.
0x4877d4–0x4877e3 then reloads volume without repeating that check.
For sample zero the address is instrument +238, beyond the 201-byte
record. The guest saw 0 for instrument 36 and 210 for 37 in the
sorted test run. The latter also takes the lookup at 0x488a3d beyond
the mixer tables into zeroed guest memory. The sorted tests supply these
bytes as explicit inputs. In normal playback the port uses the fresh
QEMU arena. At 0x48c95a the loader requests 201 + 64 × sample count
bytes. For an empty instrument, 16-byte rounding and the next 16-byte
prefix put +238 at +14 in the following instrument, the sixth byte of
its name. Beyond the final allocation a fresh arena reads zero. The
installed modules have 42 such reads in the loader check, all zero.
Marking the sixth byte in the final BGM10 name with 63 changed the
original channel level to 63. Values on a Windows heap are unknown.

## Main menu music and click setup

Verified for enabled audio and the installed stereo configuration.
The FPO entry at 0x450de0 spans 2480 bytes with four parameter bytes.
The call at 0x4512e5 uses SFX\\title.xm (0x4b96e4). After 0x40ccd0
and 0x408110, 0x4513d5 stops playback and 0x4513e9 conditionally
unloads the module. The next block selects SFX\\stats.xm (0x4b96a0)
at 0x451418. Both 0x45143e and 0x451450 call the 464-byte loader at
0x46f9f0 with the same SFX\\opclick.wav path. The returned pointers
go to 0x4b95f0 and 0x4b95f4. The paired event at 0x40d5cb uses the
first pointer for both voices.

0x45146a opens the device. 0x45147c sets music volume with speed
zero. 0x451490 and 0x451496 store the low bytes of 0x507368 and
0x54749c in the two current levels before 0x45149e starts playback
via 0x46f7f0. The caller passes 500 to the delay at 0x4514ab before
entering 0x40d910.

Verified for the isolated audio calls in `check-menu-audio`.
0x4512d6–0x45136c loads Title.xm, opens waveOut and writes the two
current volumes. There is no call to 0x46f7f0 in that block. The
module has ten channels, with device active at 0x54931b and play
flag zero at 0x54931c. The current music level is 64 with target
zero. The device still advances the mixer at 882 frames per tick.
The duration of display setup and allocation cleanup at 0x4513a2
and 0x4513a7 remains unknown. The former calls 0x40ccd0, which
requests 640 by 480 at 0x40ceac and calls GetLocalTime at 0x40ceb9.
The latter calls the 144-byte FPO routine at 0x408110. It walks the
signed count at 0x4aebdc and invokes GlobalFree at 0x408143 for
non-null entries in 0xa06fe0 whose word in 0xa10cb0 is zero. It
clears pointer slots even for entries exempt from GlobalFree and
resets the count and allocation totals. These details are from
disassembly. The audio probe skips both calls.

0x4513c3–0x451418 stops the player, runs the two 1100 ms waits
inside 0x46fbc0, unloads the module and calls 0x46f580. The latter
installs archive callbacks via 0x490d31. On the next loose load,
flag 1 at 0x46f934 selects the CRT callbacks at 0x48ff8c–0x48ffaa.
The device cursor restarts. The dword at 0x54932c and remaining
frames at 0x549324 survive 0x486eda and the reopen. With four
scripted title callbacks followed by eight during the first wait,
these fields are 104 and 695. The first menu callback ends at tick
136 with 652 frames left, compared with tick 33 and 750 frames left
on fresh entry. The new tick length is 793 frames in both cases.

Verified for the centered event. 0x40d919 clears ESI. With BX zero
at 0x40dba5, 0x40dbbd passes the second handle from 0x4b95f4, channel
zero, level 64, frequency 22000 and a final zero. After 0x40d3a0,
the branch with [0x5474b4] unequal to 999 repeats the call at 0x40dbfb.
Both go through 0x46f720. Unlike the paired event's 0x46f780, this
wrapper pushes a constant pan of 32 at 0x46f768 for 0x489a5b.

## Campaign music selection and start

Verified for the installed single-player mission inputs with sound
enabled. In the FPO entry at 0x450de0 (2480 bytes, one dword argument),
0x4513b6 calls 0x49c540 once. AND 7 at 0x4513bb supplies the dword
at 0x4b95f8. The draw precedes the menu. It is independent of the
terrain draw at 0x402e3d. The port takes the CRT state immediately
before this draw as an input for isolated previews.

The player-count word at 0x803c40 comes from 0x4e7350 at 0x40fbdd.
With count one, 0x413637 sign-extends the mission word at 0x8574f8,
adds 0x4b95f8 and divides by 15 with CDQ and IDIV. The remainder
indexes dwords at 0x4aa228 (file offset 0xa8c28). The first fifteen
values are 1 through 10, then 1, 12, 14, 10 and 17. The sixteenth
entry is outside this branch. 0x413663 formats the filename into
EBP-0x170. Terrain word 3 at 0x70db34 replaces the result with
`sfx\bgm18.xm` at 0x4136d3. The loader at 0x46f810 (480 bytes,
one dword argument) receives this buffer at 0x4136e2. The loaded
word at 0x4b95ec becomes one. The separate display calculation at
0x46fc40 uses divisor 13 and another table. The audio path uses 15.

BGM10 occurs for remainders 9 and 13 outside terrain 3. The installed
missions with at least one such offset are G2–G4, G6, G7, G9, G10,
G12, G13, B2–B4, B6–B9 and B11–B13. G9 with CRT state 3 selects
offset 0 and reaches the unknown heap byte at 0x4877e3 during playback.

0x414c8b opens waveOut with the XM player stopped, copies the two
current volume bytes and sets music volume at speed zero. With sound
and the loaded word enabled, 0x41cf32–0x41cfb6 sets music volume,
reopens waveOut at 0x41cf6d and calls 0x489696 with (1, 0). The
decrement at 0x4896c1 sets the order byte at 0x549288 to 255. The
second volume call precedes 0x46f7f0 at 0x41cfae. Tick count and
remaining frames survive the device restart. The mission loading
and launch blocks have no individual FPO entries. These comparisons
isolate the audio calls. See [gameplay with sound](qemu-probe.md#gameplay-with-sound)
for event selection. Native timing is unknown. Multiplayer is deferred.

### Mission effect list and positional dispatch

Observed in an isolated QEMU run of 0x41376a–0x414a1e. Stop before
the progress check, read the count word at 0x716624, then read 100
dwords at 0x719fd0 and 100 slots of 40 bytes at 0x804720. The original
wrote 78 entries with 74 distinct paths from buildcli.smp through
indfs.wav. All paths resolve under SFX. The counts for channel values
1 through 6 are 31, 9, 7, 5, 8 and 18 respectively.

From disassembly, 0x414a95 clears 100 pointers at 0x859590. 0x414b2b
loads one sample per slot, followed by two Opclick.wav loads at
0x414bc6 and 0x414bd8. At 0x42a992 and 0x45acac the same index selects
a handle and channel for 0x416e20. This routine uses the two camera
words at 0x7168ce and 0x71693e plus 10 and 7, calls 0x402300 at
0x416ed3 and only calls 0x46f6b0 above level 4. The latter (FPO
length 112, 16 argument bytes) reads the sample rate at +0x34.
Verified by `check-mission-audio` for the installed slots and the
scripted positional events. See the emplacement and projectile
comparisons for gameplay callers.

0x416e20 and 0x402300 lack individual FPO entries. The former takes
the larger absolute coordinate difference plus one quarter of the
smaller, adds half of that signed word truncated toward zero, then
clamps to 0–80. After subtracting seven, positive excess reduces
level 64. A final level of four or less suppresses the call.
0x416ed3 passes signed horizontal displacement and twice the negated
vertical displacement as wrapped words. At 0x402354 DIV computes
a 16-bit fraction. The shift and mask select one of 512 words at
0x4ad690. Equal magnitudes including (0, 0) give 0x2000 before the
XOR and addition from 0x4ada90.

0x416ee5 compares the high angle byte plus 64 modulo 256 with 128.
Above 128 it sets pan bit 7, reversing the right channel in the MMX
mixer. The lower bits are 32 plus half the signed horizontal word
truncated toward zero and clamped to ±30. 0x489b8b uses a signed
comparison, preserving the high bit. The probe reads pan and level
at 0x547795 and 0x547796 and the start tick at 0x5477c8, with a
stride of 80 bytes per channel.

Gameplay sound writes, checked with [the original mixer](qemu-probe.md#gameplay-with-sound).
0x42a983 skips index -1, otherwise passes the indexed sample and
channel to 0x416e20 and stores ESI at 0x9e3bc0 + 4 × channel.
0x45ac95 and 0x45aca3 shift the dwords at 0x71b614 and 0x71b610
plus EBX right by 21 with SAR before calling 0x416e20. At 0x45b4ea
the signed index comes from 0x4c174c with a 32-byte stride. Another
path at 0x45b686 resets an elapsed counter and plays slot 33 twice,
first on its assigned channel and then on the next channel. The two
stores at 0x45b6e3 and 0x45b6ec write the same value to consecutive
entries. These are the source slots associated with the effect
channels. The 15 direct references to 0x9e3bc0 and 0x9e3bc4 in the
pinned image are stores. No later read has been identified.

### Type 29 countdown and paired effect

Verified for the countdown and phase 999 branch. The type table at
0x4c1730 has 32-byte rows. Row 29 supplies the initial signed word
900 at 0x4c1ad8 and update pointer 0x45b5a0 at 0x4c1ae4. 0x429f37
and 0x429f56 copy the word to a dword. The update has an FPO length
of 1744 bytes, 40 local bytes and one four-byte record index. Multiply
the index by 0x410 to obtain the displacement for the addresses below.

The routine clears 0x71b690 and 0x71b694 to -1. A value of -1 at
0x71b688 becomes one and sets 0x71b65c to one. A positive value sets
0x71b68c to 999 and clears 0x71b630. At 900 it requests XM order
34 via 0x416f90 before subtracting the signed delta at 0x6df0f8.
A nonpositive result clamps to zero. Phase 999 changes to zero only
when 0x71b630 exceeds 50. Other expired phases reach 0x45b733.

If the remaining count is positive, the update adds the delta to
0x71b638. The sound requires a strict greater-than comparison with
25 plus the remaining count shifted right four. It resets 0x71b638,
shifts 0x71b610 and 0x71b614 right 21 with SAR, then dispatches
slot 33 to channels 6 and 7. The two stores at 0x45b6e3 and
0x45b6ec write the object index even if the distance check suppressed
both calls. Downstream use of this channel state remains unknown.

0x416f90 stores the full request at 0x4b565c, calls 0x489696 with
selector one, then restores configured music volume when enabled.
Requests 253–255 first add two and the current order with byte wrap.
A result above the last order returns 16 with no change. Success
stores the result minus one at 0x549288 and clears 0x549285 and
0x4c7c19. The pattern changes at the next row boundary. The initial
mission request of zero also uses this path. The release request at
0x45bc51 uses order 28.

### Type 29 after expiration

Verified with no eligible targets. Phase 1 calls 0x429de0 with type
11, owner 1, integer pixel coordinates and two -1 arguments. The scan
at 0x429e25 stops before 0x74f6d0 (205 slots). Row 0x4c1890 supplies
the dimensions, initial counters and dispatch pointers. The allocator
writes selected fields in the first free record and preserves the rest.

Phases 0 through 7 scan buildings and units from the phase index in
steps of seven through the signed high indices at 0x83a402 and
0x6e5b38. With 0x71b65c equal to one, buildings with a different
owner are skipped. Eligible targets enter 0x45b7ea and 0x45b96e
as described below. The phase increments at 0x45ba93. If 0x9d6304 was
clear, the routine sets both 0x6df3d4 and 0x9d6304 after checking
the new phase. Only phase 4 visits the map objects. Both coordinate
distances must be at most ten tiles. At 0x45bbc8 the unsigned grid
word must equal the signed base tile plus column plus 20 times row.
Matching words at 0x773450 increase by 330.

At phase time 71 or higher the update sets 0x6df3d4 and calls
0x4215d0. Its call to 0x41e900 marks cells in 0x668cf0 and 0x70e620
with 2 and 3. The owner clears and the last slot index at 0x804310
decrements once if equal. Order 28 precedes the clear of 0x9d6304.
The port covers the normal grid writes. It omits the SEH diagnostic
string copy (CRT strncpy at 0x49d4c0) and exception handler.
The next section on frame dispatch describes the phase clock and reset.

### CRT and game tables

Verified callers in 0x402390 and 0x4716e0. 0x49c500 probes a large
stack allocation in 4096-byte steps with the byte count in EAX.
0x49c4e0 (24 FPO bytes, 8 fixed argument bytes) forwards the stream,
format and argument list to 0x49fbd0 for fscanf. 0x49c4a0 compares
bounded strings, using the count at EBP+16 and returning zero for
a zero count. The file layout, table bases and binding addresses
are in [data formats](data-formats.md). The memory stream comparison
is in [the probe notes](qemu-probe.md).

### Type 29 targets and effect creation

Verified with the tables loaded through 0x402390. 0x429de0 has no
FPO record. Its prologue and the 24-byte caller cleanup establish
six arguments. The signed words are type, owner, pixel X and Y,
building and unit. The last two go to +0x94 and +0x90 respectively.
0x429e0e uses the upper bound 0x7533c0 for type 27. Other types stop
at 0x74f6d0. The first zero owner wins, even in an old slot with
nonzero data. 0x429ed5 copies the initial frame and delay, then
0x429f2b through 0x429f44 copy three dwords from the type row.

The building loop uses 0x805df0, stride 224, with position at +24/+28
and size at +32/+36, all dwords. The unit loop uses 0x67fe10, stride
1744, with 16.16 pixel positions at +24/+28. 0x429cd0 (four arguments,
no FPO entry) takes the larger absolute pixel difference plus the
smaller shifted right two. The caller sign extends AX. A positive
0x9d5a20[owner] doubles distance before the signed cutoff at 500.
Division by 64 then two, adding one and shifting left 15 gives the
divisor for 0x4463d0. These are signed divisions toward zero.

The building path halves the base for a positive flag before applying
the bounds at 0x45b885 and 0x45b898. The unit minimum at 0x45b9d2
applies before halving. The installed overrides give a building minimum
of 760 and unit minimum of 530. The flag also caps the quotients at
160 and 58 respectively, in 16.16 units. The routine clears both
attacker references, dwords at +124/+128 for buildings or words at
+164/+166 for units. This happens even if 0x42bd90 later rejects the
target. A positive amount creates type 4 before the health update.
Failed allocation does not suppress the update.

0x42bd90 has no FPO entry. Each caller removes 12 bytes. Type 29
makes single-player calls with no remaining attacker.
Building health at +84 is bounded by +88 shifted left 16. Mode one
at 0x83e4d0 excludes building type zero here. The byte at unit +0x689
can halve a positive amount with bit 2. The dword at +16 is bounded
by the signed word at +20 shifted left 16. For a nonzero unit table
word at +28 and a clear unit +0x6cc, health at most one sixth of the
maximum triggers three CRT draws when the low nibble of 0x6df3b0
is 5. A value at most 0x600 triggers independently of this nibble,
clamping health to 0x600. 0x42c4ef uses the low two bits plus five
and maps eight back to five. 0x42c561 suppresses the death marker
at +40 for states above 500 except 915. The cleared attacker indices
take the return at 0x42c878. For credit see [projectiles](#projectiles-and-credit).

### Projectiles and credit

Verified with the original draw, collision and damage entry points.
At 0x42fac0 and 0x42fda0 the sorted draw loop advances the shot by
eight direction-table units per tick. The latter consumes a CRT draw
before the loop and again for each glow, including offscreen. At
0x42a140 read the current target from the firing unit (+0x46, +0x48)
or building (+0x8c). 0x4308f0 checks only those rows. A miss tries
the position half a velocity earlier before the wall scan.

* 0x42a5fd indexes the upgrade table by weapon. 0x42a6a0 adds
  0x3000 per rank, then applies the two doubling flags. At 0x42aa45
  a named splash target needs distance below 64. Other units at 64
  still count. The primary hit halves the remaining multiplier.
  0x42ac7b reads Y velocity at the unit index in EBP−2, which can
  still contain the firing building's team number. For a building
  alone 0x42ad20 reads the absent shooter's owner at 0x67f740 in
  the map O layer.
* With 0x71667c set, 0x42bd90 sends the requested damage and
  predicted health. 0x445d11 calls the same routine before restoring
  the prediction, even when a shield changed the result. When three
  smoke objects were requested, 0x42c51e can set the kill flag at
  positive HP and replace the team comparison word with the firing
  unit index. A previous marker at +0x28 suppresses repeat credit.
* 0x42ca11 scans allies attacking the same target for experience.
  0x42cc34 awards cash only when allocation succeeds. Effect 28 reads
  labels from 0x4af7a8 and amounts come from 0x4af7e0. Index one
  displays 200 and pays 250. The rank label uses +0x5c = 999.

### Smoke and lights

Verified from 0x45d3e0, 0x495e50, 0x495f00, 0x496040 and 0x49c240.
Each outdoor type 26 emits two particles starting at 0x54c688, stride
32. A single CRT draw gives the offset and lifetime. The scan reuses
holes below 0x4d8a30. Two updates per fog command store intermediate
velocities as binary32. Draw the fourteen inclusive span lists from
0x4d9798 before fog. Each darkened word sums three successive masked
halves. 0x49776e builds the two square root tables for 0x49ac90.
The glow starts at word 515 minus the even half width, with the last
pair reading beyond the freshly written colours.

### Frame dispatch for effects 4, 11 and 29

Verified at the original callback boundaries with WinDirect zero.
The calls at 0x418742 and 0x418859 enter 0x45b430 (352 FPO bytes,
zero arguments). A negative high index returns before the flag reset.
Otherwise 0x45b44a clears 0x9d6304 once for the pass. 0x45b564
calls the pointer at +0x9c on an active object. 0x45b571 rereads
the signed high word after each callback. A positive delay at +0xac
takes the validation path for the unit at +0x90 and building at
+0x94 instead. Invalid targets release the object. At expiration
0x45b51a requests a positional sound if the type row's word at +28
is present. The channel records the object index. A linked unit
receives the packed pixel position at +0x9c.

0x45c290 and 0x45cff0 each have 240 FPO bytes and one argument.
The first uses the slot index to stagger type 4 and conditionally
takes a second CRT draw at 0x45c2fb. The second toggles 0x4e0c08
for type 11. Each advances at most one frame per call. WinDirect
is the word at 0x5474a8 from 0x494d7f. A nonzero value can reach
the unported display call at 0x44e540.

0x418962 calls 0x42de70 to collect effects. 0x430ab0 stores index,
kind, X and Y separately at 0x668920, 0x70e430, 0x7534d0 and
0x754bf0. The signed word count at 0x77b4d8 stops at 450. The
selection sort at 0x4189e9 swaps the first maximum Y then X into
the end of the unsorted permutation at 0x6729c0. This can reorder
equal positions. 0x418aed enters 0x431040 (see
[Drawing passes](#drawing-passes)), which dispatches through
+0xa0 at 0x431102. Type 11 returns immediately at 0x42ea20.
Type 4 marks its own rectangle at 0x42e831 or 0x42e862. Type 29
gets the ordinary redraw call at 0x43116a after its callback.

0x42e130 returns while the count is positive. At zero with 0x4afbe4
clear, it creates type 11 on the first draw and adds two to +0x30
at 0x42e197. With a nonzero pointer and within the signed bounds
it queues the animation through 0x493970, increments by one and
marks the clipped 20 by 16 rectangle in 0x668cf0. Outside the bounds
it increments by one without queueing. The nonzero input is a probe
condition. The pinned image defaults to zero and clears the pointer
at 0x41001a and 0x414d0d. No native nonzero assignment is known.

The 28-byte display commands start eight bytes into the buffer at
0x4d7dd4. 0x492b70 initializes three buffers. 0x492bd0 clears the
active header only. 0x493090 sets command 11 and just the last
argument at +10. 0x493970 sets command 1, pointer +0, X +8, Y +10
and frame +12. Both stop at 2048 entries. This comparison ends
before display consumption and excludes the unit and building passes.

## Mission loop and window dispatch

Inferred from the pinned executable. Reproduce with objdump over
0x41cd90–0x41d217 and resolve imports with scripts/pe_info.py.
Neither 0x41cd90 nor 0x416fe0 has an FPO start record. The registered
window procedure forwards all four arguments at 0x495174 to 0x4052a0,
which forwards them at 0x4052b4 to 0x4052c0 (3184 FPO bytes, 16 argument
bytes). Both wrappers return with RET 16.

WinMain calls 0x450de0 at 0x494ed3. At 0x451646 the latter calls
0x40f2d0 and enters 0x41cd90 at 0x451656 only for AX zero.
0x41cfdd jumps directly to 0x41d071 for one player. The call there
samples timeGetTime (IAT 0xac4658) into dword 0x92ab24. The earlier
sample at 0x41cff9 belongs to network setup. After 0x492b70, the word
at 0x6e5a60 must equal one to enter or repeat the loop.

- 0x41d0c7–0x41d0ed polls until the unsigned 32-bit difference from
  baseline, stored at 0x90a284, yields a nonzero quotient on division
  by 50. 0x41d0ef–0x41d0f7 advances baseline by 50 times the quotient.
  A 129 ms difference therefore leaves 29 ms toward the next iteration.
  Calls within the iteration can reset baseline at 0x4171f2 and 0x41ccff.
- Each of the first quotient minus one steps calls 0x492ba0,
  0x416fe0(1), 0x492bf0 in order. A zero run word skips straight to
  0x41d174. Otherwise one PeekMessageA with removal for the handle
  at 0xac2930 conditionally translates and dispatches one message.
- 0x41d156 checks the word again before the last step. At 0x41d174
  the game makes ten message polls even if the queue is empty.
  It then calls 0x495bb0 and 0x41c860, copies 256 bytes from 0x4b8020
  into 0x4f7358 + 1024 times the low six bits of word 0x507474,
  advances that index modulo 64 and calls 0x492c00 before testing
  the run word at 0x41d209.

Verified for scripted ticks and messages by
[check-mission-loop](qemu-probe.md#mission-loop-and-fog-comparison):
elapsed 49 then 50, 129 (one catch-up step), a wrapped tick counter,
the run word cleared during a catch-up step, during the first poll and
during the third poll, a step that rewrites baseline and run word, and
a run word of two on entry. 0x416fe0 is replaced by a probe callback.
This fixture leaves 0x4d7db4 zero at 0x492c4e, skipping the lock
at 0x492c7f. 0x492c08 sets the submission flag at 0x4d7de0 to one. Native timing remains unverified.

### Key check after each iteration

Verified by check-mission-loop. 0x41c860 has no FPO record (frame
pointer, 0x58 local bytes, ends at 0x41cd14). Its callers are 0x41d1bf
in the loop and 0x41cd20, a second iteration tail that also records
0x4b8020 and calls 0x492c00. No direct call, relative jump or stored
pointer to 0x41cd20 was found in the pinned executable. The live
loop calls 0x492c00 at 0x41d1fa, clears 0x4b570c at 0x41d1ff and
tests the run word at 0x41d209, the mission probe's observation point.

- 0x41c866–0x41c8a1 strncpy 256 bytes of "Check keys ESC..." (0x4b800c)
  into the history ring and advance word 0x507474 modulo 64. The loop's
  own 0x4b8020 record ("Simons Blitlist...") therefore lands in the next
  slot. The ring is a debug trace; nothing reads it in this path.
- If word 0x71b3e2 is zero, or word 0x716632 is nonzero, 0x41ccf9 stores
  timeGetTime into the baseline 0x92ab24. **Every ordinary iteration
  therefore restarts the 50 ms interval from the time after drawing**,
  so the catch-up steps at 0x41d0f9 happen only when the poll itself
  ran long or a step rewrote the baseline.
- Otherwise word 0x71b3e2 becomes zero. With signed word 0x803c40
  greater than one, dword 0x66d3a0 becomes one minus itself (five becomes
  -4) and the function returns without the baseline reset.
- With one player or fewer, 0x41c8ef opens the in-game options screen:
  5 × 5 sampled 128 × 96 thumbnail into 0x8319f0 via 0x494a20 and the
  palette, 0x40caf0, 0x43f7f0, then a display mode reset through
  0x494a50/0x4948d0 (8 or 16 bit by 0x50748c and 0x5474a4, 320 × 240
  first if 0x5474a4 is one), `GFX\pal%d.xfd` reload, palette restore
  and 0x8564ec restore. Verified by [the options probe](qemu-probe.md#in-game-options).
  The read at 0x494a20 clears AL. Every byte of the thumbnail therefore
  comes from the same palette index via 0xaa2820[0]. Values 1 and 159
  increment. The indexed palette calls reach a RET at 0x4948e0. Other
  depths take 32 waits of 16 ms at 0x40caf0.
- At 0x43f7f0 the menu drains the previous press. IDs 0 through 6 resume,
  save, load, restart, quit, exit and edit sound. The speed written out
  is 4 minus 0x4afbe0. Speed 1 restores step 3. 0x41ccf9 replaces the
  time baseline after loading the mission palette and XFD again.
- 0x41cd09 always clears dword 0x4af818 (set to one at 0x41c8ef).

Ported in `source/core/mission_loop.cpp` and `mission_options.cpp`.

### Simulation step prefix

Verified for single player by
[check-mission-step](qemu-probe.md#simulation-step-prefix-comparison)
from entry to 0x418af2 after DrawSortedDrawList (0x418b06 with a
zero argument, 0x418b2e when paused), including the state CRC, the
economy pass, alerts, the flame texture, input, the message queue,
ScrollMap, ReDrawRadar, the mission triggers, game speed, the updates,
DrawBuildings, DrawVehicles, DrawEffects, DrawBits, SortDrawList and
DrawSortedDrawList. 0x416fe0 has no FPO
record; it is one frame-pointer function of 0x228 local bytes running
to RET at 0x41c81e (about 22 KB) and makes 245 calls, among them the
already ported 0x42de70, 0x45b430, 0x429de0, 0x424c20, 0x416e20,
0x406000/0x406140/0x406280/0x4062e0 and 0x401930.

- 0x416fec calls 0x450bf0 (cursor poll, see the flip chain). Word
  0x6df0f8 takes the low word of 0x4afbe0 and dword 0x71b5f4 the old
  0x8564ec. 0x8564ec and 0x4b5664 become zero, 0x90a26c three,
  0x9e0c10 -1, and 0x4afbe8 is decremented.
- For signed word count 0x716624, each positive dword at 0x6cc940 is
  reduced by the signed 0x6df0f8 and clamped at zero. Only the sign
  bit is tested, so a negative frame time raises delays and 0x7fffffff
  minus -2 wraps negative and becomes zero.
- 0x417076 loops on IAT 0xac4490 with argument zero, setting word
  0x9e2570 to one, while 0x4aea54 is zero or 0x4aea50 is nonzero
  (inactive application). If 0x9e2570 is one afterwards, 0x4170a2
  repeats the palette and XFD reload seen in 0x41c860, resets the
  baseline from timeGetTime, sets 0x6df0f8 and 0x71b5f4 to one and
  clears 0x9e2570 and 0x8564ec.
- 0x417214 calls 0x4011a0. With word 0x803c40 equal to one it only
  sets 0xa54c00[0x668ccc + 8 × 0x83a3f6] to one and the same index in
  0xa539f0 to -1. The history ring then records "UpDateQBuffers().",
  "UnQBlit()." and "UnQPlot()." before 0x494950, 0x4949f0 and
  0x494a10, which are each a bare RET, then "BeginCurrentFrame()."
  before 0x401d30.
  Between them 0xa820e4 becomes zero, 0xa820dc one and 0x4011a0
  runs again.
- 0x417319 calls 0x401d30 (688 FPO bytes), the lockstep wait. It
  formats debug lines at 0xa133d0 + 256 × 0x4aea5c while 0x4aea58 is
  set; the only store to 0x4aea58 (0x40118e in 0x4010d0) writes zero,
  and the 2040-line limit would run past 0xa239d4 after 262 lines.
  When word 0x67fd94 has its low five bits clear it stores the
  [state CRC](#state-checksum) from 0x435fb0 into 0xa55e00[0x67fd94];
  otherwise it stores zero there.
  It calls timeGetTime once, then loops: every 20th pass it compares
  the absolute elapsed time with 40000 ms and calls 0x406280. A player
  other than the local one whose 0x9d6314 entry and 0xa54c04 frame slot
  are both zero is missing; the first sighting sets 0xa239d8/dc/d4 and
  a 65-pass countdown, and losing the local player shows "Major
  Error: Lost own packet!!" via 0x405060. Each missing pass calls
  0x4011a0 again. After the loop it clears the players' frame slots
  and 48 rows of 0xa239f4 + 0x600 × 0x83a3f6, sets 0x4ad440 to -1
  and records a CRC mismatch from 0xa56010 in 0x4ad440, 0xa239e8 and
  0xa54bf4. In single player with the local player one, the loop ends
  on the first pass. Port: `begin_step` in `source/core/mission_step.cpp`,
  which still stops at the debug log and multiplayer 0x4011a0.
  [Display recovery](qemu-probe.md#display-recovery) verifies 0x4170a2.
  It writes 3 to 0x4afbe0 and 1 to 0x507478. Both this path and
  0x41cb7b shift the palette block right by two before loading the
  variants, XFD and shade tables and left by two afterwards. Terrain
  two, missions 3, 9 and 12 read the first variant set with the third XFD.
- 0x41731e adds the signed 0x6df0f8 to dword 0x8046e8. Unless the sum
  exceeds dword 0x8046f0 (signed), the step continues at 0x41781c.
  Otherwise 0x8046f0 is subtracted and the [economy pass](#economy-pass)
  runs.

### State checksum

Verified by [check-state-checksum](qemu-probe.md#state-checksum-comparison).
0x435fb0 (no FPO record) is a reflected CRC-32 with initial value
0xffffffff and no final inversion. The table at 0x4af018 equals the
standard 0xedb88320 table; 0x42f408 also reads it. The running value
lives in 0x4b6530 and a byte count in 0x4b6534. Port:
`source/core/state_checksum.cpp`.

1. Inline loops hash words 0x834f88, 0x803c40, 0x6cdf10, 0x8046ec,
   0x8574f8 (mission number passed to 0x402ae0), 0x70db34 (terrain),
   0x83a402, 0x6e5b38, then 0x834a00 (0x20 bytes), 0x85e7d0 (0x10),
   0x834a80 (0x500), 0x70db80 (0xa0) and 0x716d70 (0x10). The count is
   then set to 0x5f0, not added.
2. Units 0 through signed word 0x6e5b38 inclusive, stride 0x6d0 from
   0x67fe10: offsets 0x00, 0x0c (2), 0x18, 0x1c, 0x2c, 0x30 (4), 0x02
   (2), 0x10 (4), 0x14, 0x92, 0x98, 0x96, 0x40, 0x42, 0x48, 0x46, 0x62,
   0x64, 0xa0, 0xa2 (2), 0x688 (4), 0x652, 0x6cc, 0x670 (2). From 0x64
   on, through 0x446400(address, length), which adds the length to
   the count even when it is not positive.
3. Buildings 0 through signed word 0x83a402 inclusive, stride 0xe0
   from 0x805df0: dwords at 0x00, 0x08, 0x04, 0x54, 0x68, 0x58, 0x18,
   0x1c.
4. 0x90a27c (main table cursor, 4), 0x70db60, 0x6dd2a0, 0x719f90,
   0x6dd180, 0x8046d0, 0x66d8f0 (0x10 each), deck 0x4afa58 and hands
   0x75ba20 (0x80 each), 0x8046e8 (4), 0x835260, 0x7f7e00, 0x9d5aa0,
   0x9d5a20, 0x9d5ac0, 0x9d5a70, 0x9094c0, 0x909510, 0x92ab00, 0x90a240,
   0x9d62e0, 0x9d49d0 (0x20 each), 0x90a264, 0x4afad8, 0x4afadc (4
   each), 0x9d6340, 0x90aad0, 0x9e2d90, 0x9dbbd0, 0x9e2520 and 0x9e2550
   (0x20 each). It returns 0x4b6530.

The port keeps 0x8574f8 and the five per-player arrays from 0x90aad0
in `ChecksumGlobals`; they are first written inside 0x416fe0
(0x41ac76 onwards). 0x9d5a70 had two copies in the port; buildings
now read the reset counter row that 0x40f504 clears.

### Economy pass

Verified for single player by check-mission-step (0x41733f..0x41781c).
Port: `economy_pass` in `source/core/mission_step.cpp`.

- For each team row 0–7, the allotment is (4 × 0x835260 + 20) × 375,
  or zero when cash 0x834a00 is at least 50000 (signed). Rows above
  the signed player count are paid; human rows only while the profile
  tech level 0xa23500 is positive. Paid rows add the allotment to
  0x834a00 and 0x9094e0. 0x994980 (kills this period) is cleared for
  every row afterwards. 15 − kills, clamped at zero, is stored in
  EBP−0x10 and overwritten before any read.
- For the local row, CRT sprintf (0x49c430) formats GameText row 0
  ("Budget Allotment: %dcr Kills:%d") into 0x4dc128 with the
  allotment and kills. Unless message flag 0x83a3f0 is one, the new
  text differs from row 278 ("(Power Up:)") in its first eight bytes
  (CRT strncmp 0x49c4a0) and the current message 0x66d1a0 matches it,
  the text is copied to 0x66d1a0, 0x83a3f0 set, 0x834f80 cleared,
  0x8350e0 set to its length and 0x859526 to 400 + 2 × length.
- 0x4afadc counts allotments. It is cleared in G missions 2 and 4 and
  B mission 3 of a single-player campaign (0x5474b4 side, 0x8574f8,
  0x719fa4 zero). At two, on terrain other than 3, it is cleared and
  each team 1 through signed 0x834f88 (except the local team in
  single-player campaign B mission 2) gets the deck card at cursor
  0x4afad8 in its first empty hand slot. Cards whose minimum tech level
  (dword 0x4af978) exceeds the team's 0x835260 are skipped. Single
  player maps 15, 17, 18 and again 15 to 4, 32, 3 and 4; multiplayer
  maps 42 to 4 and 45 to 32. The cursor advances past the dealt card
  and wraps at 64. On terrain 3 the counter keeps rising and never
  deals again.
- A second pass counts each team's cards into EBP−0x228 and, for cards
  above their limit (word 0x4af908), scans up to 50 deck entries from
  index zero. On a candidate under its own limit, 0x417795 writes the
  candidate's index, then that plus one, into the held card's count;
  the hand is not changed. Only the single-player substitutions above
  reach the hand, so the scan has no visible effect in single player.

### Alerts and flame seed

Verified for single player by check-mission-step (0x41781c..0x417ad9).
Port: `alert_pass` in `source/core/mission_step.cpp`.

- Dword 0x773400 (base alarm level) is decremented and clamped at zero;
  a positive 0x7ffee0 is decremented. Above 150 with 0x7ffee0 zero,
  0x46f640 plays the sample at 0x85964c, 0x773400 is cleared and
  0x7ffee0 set to 3000. 0x46f640 returns at once while word 0x4d85a0
  is zero or the sample is null, and plays through 0x489a5b only when
  0x4c4620 is one. See the sample 47 comparison below.
- Teams 1 through signed 0x834f88 do the same with 0x719fb0[team] and
  0x859560[team]. A report formats GameText row 1 + ((0x6df3b0 & 6)
  >> 1) into 0x90a9d0 with the rank string from the pointer table at
  0x4baf08 (rows 205–210; entries 8–11 are null and print "(null)")
  indexed by 0x835260[team], and the team name at 0x78b770 + 128 ×
  team. strcpy puts it at 0x90a5c0 + 256 × 0x92ab58 and byte 0x2d of
  that line is cleared. The write index advances modulo 4 and pushes
  the read index 0x9d5a44 when they meet. 0x909500 receives the
  pointer 0x4afbf0[0x6df3b0 & 3] (rows 236–239).
- 0x417a23 calls 0x4011a0. 0x7733f8 accumulates the frame time; while
  word 0x8464ec is nonzero and below 900 (signed), passing 3600
  (unsigned) clears both.
- 0x417a66 copies the 32 bytes at 0x8042d0 to 0x8528f0, which is the
  bottom row of the flame texture 0x852510, then adds
  (effects draw & 3) − 1 to bytes 14–19 of 0x8042d0, clamped to
  250–255.

### Flame texture and input

Verified for single player by check-mission-step (0x417ad9..0x417d32).
Port: `animate_fire` in `source/core/fire.cpp` and `input_pass` in
`source/core/mission_step.cpp`.

- 0x40cf20(0x852510, 32, 32) has no FPO record and draws only from the
  effects cursor 0x9d49c0. Its parameters are read-only words: 30
  (0x4b0cc8), 10 (0x4b0ccc), 2 (0x4b0cd0), 3 (0x4b0cd4), 50 (0x4b0cd8)
  and 0xffff (0x4b0cdc).
  1. Column by column, a cell of at least 30 away from the side columns
     writes value − (draw mod 30), clamped to 0–255, to column
     x + (draw & 3) − 1 of the row above when that column exists;
     otherwise the cell above is cleared.
  2. Bottom cells of at least 50 add 0xffff − 10 + (draw mod 21) in 16
     bits; others above 10 add draw mod 3. Results above 255 become 255.
  3. Width / 8 − 1 draws clear bottom cell r and cell 32 × 32 − r − 1.
  4. Bottom cells 2 to 29 become the signed average of five neighbours,
     left to right in place.
- 0x417af3 maps the texture through 0x9d5ef0 into 0x716940.
- While word 0x77b760 is set, "TotalRedraw!." is recorded; at two
  0x493060 clears the 640 × 480 surface at 0x4d7dc8 when present
  (0x4948e0 is a bare RET); reaching zero sets 0x6df3d4 and 0x83a3f2
  to one and 0x803160, 0x83a400 and 0x7733b0 to three.
- After "Getting input." the previous key, left, right, x and y are
  saved to 0x763390, 0x754fa0, 0x8056c0, 0x7733a4 and 0x7733ac.
  0x406000 and 0x406140 return x and y (origins 0xa133c4/c6, clamps
  639 and 479, or the raw value clamped in place when 0xaa2244 is set,
  or raw after two single polls when 0x5474a8 is one), 0x406280 the
  left button after six polls, 0x4062e0 the right button after one,
  one and six. Every batch repeats while 0x507364 is one.
- 0x7167de is set on a new left press. Shift (0x716632) and control
  (0x803154) combine scan codes 0x36/0x2a and 0x9d/0x1d of the key
  table 0x71b3e0.
- Unless the previous key word 0x67fdbc is −5, it is stored in EBP−4.
  The first held scan code other than those four becomes 0x67fdbc
  (−1 if none); equal to EBP−4 it becomes −5. When the previous key was
  −5, EBP−4 holds whatever this call last wrote there (the deal's scan
  cursor) or stale stack. The scheduler supplies the previous return
  address when known. An isolated caller must specify the prior value
  if the comparison reaches this read. See [live mission display](#live-mission-display). With word
  0x834fb0 set the key moves to 0x70e354 and 0x67fdbc becomes −1.

### Message queue

Verified for single player by check-mission-step (0x417d32..0x418110).
Port: `message_pass` in `source/core/mission_step.cpp`.

- 0x7168ce and 0x71693e copy 0x859528 and 0x85952a. "ExecMessageQueue()."
  is recorded twice, with 0x71667c cleared between.
- 0x445930 runs the messages of turn 0x83a3f6. Entry i is 44 bytes at
  0x79fdf0 + 44 × (64 × turn + i): type byte, player byte, team word,
  then arguments from +4. The count is the signed word
  0x66d910[turn], read again on every iteration. For each player 1 to
  0x803c40 and each team 0 to 7, entries with that player and team
  whose type is neither 0 nor 0x7f are dispatched through the byte
  table 0x4461ec and jump table 0x4461a8, then marked done with type 0
  and player 200. Types 3 and 4 do nothing else. Handlers: 1 0x4459f8,
  2 0x445a2a, 5 0x445af4, 6 0x445b1f, 7 0x445b65, 8 0x445bab, 9
  0x445bd0, 10 0x445c1a, 11 0x445c3f, 13 0x445cdc, 14 0x445d11, 20
  0x445d83, 50 0x445da4, 99 0x445dd8 (subtype 1 ends the mission, 2
  and 3 remove a team's units through 0x42d420 and buildings through
  0x42ccc0, 3 also announces it), 101 0x445fff; other types log
  "NetError: Unknown Packet Type." through 0x405060. Types 3, 4 and 6
  are ported. Type 6 (0x445b1f) calls VehicleOrders(word +0xe, +4, +6,
  +8, +0xa, +0xc) unless the unit word is −1; it is the command 6 that
  VehicleOrders queues, executed with 0x71667c = 0 so the order is
  applied directly.
- Afterwards 0x66d910[turn] is cleared. With at most one player the
  turn becomes zero; 0x9d63b0[turn] is cleared; with more players the
  turn advances modulo 128. 0x4011a0 then marks the frame for the new
  turn and 0x71667c becomes one.
- In multiplayer or mode 1 (0x719fa4), 0x417de6 posts status messages
  (type 99) to the outgoing queue 0x671a20 (64 entries of 42 bytes,
  write index 0x66ccf0, read index 0x834f94). Bytes 6 to 37 of each
  come from the previous contents of EBP−0x92. S101–105 seed this
  range. The receiver never inspects these bytes. The port retains the
  status buffer across steps. Arbitrary Windows stack contents are unknown.
- A positive time-out counter 0x90a210[local team] grows by 0x90a26c.
  Past 25200 (signed) it is set to 25200 and message 99/2 is posted,
  unless the write index plus two equals the read index. Verified by S101.
- "ScrollMap()." is recorded before 0x41d750.

### ScrollMap

Verified by check-mission-step (0x41d750, seven scenarios). Port:
`scroll_map` in `source/core/mission_step.cpp`; command 5 is
`DrawQueue::map`.

- Steps are 2 for the screen edges and 1 for the arrow keys, both 0
  when 0x4b570c is already one. Every scroll sets 0x6df3d4 and
  0x4b570c; the frame present at 0x41cd20 clears 0x4b570c.
- With 0x668cce one (following a unit), the unit 0x78bd70 must exist:
  index −1, or team word and word +0xc both zero, or a team other than
  0x668ccc stop following and set 0x83a3f2.
- Fresh presses compare 0x67fdbc with the previous key 0x763390.
  Scan code 0x17 off terrain 3 toggles 0x668cce between 2 and 0,
  clears the key and sets 0x83a3f2. Tab (0x0f) clears the key, toggles
  the radar 0x71a2d8 and sets 0x6df3d4 and 0x83a3f2.
- Keys 0xc8, 0xd0, 0xcb and 0xcd move 0x85952a and 0x859528. Moving
  down or right stops at 128 − 0x7166a4 or 128 − 0x80315c (13 and 20
  rows and columns); moving up or left stops at zero, tested on the
  16-bit result.
- With the radar shown, a point inside the 128 × 128 square at
  (0x66cdc8, 0x66d194) reads the packed tile at 0x7633a0[128X + Y].
  A new left press there centres the view (half the view size,
  truncated, is subtracted from the high and low words), clamps it
  and sets 0x85e776. While 0x85e776 and the left button stay set the
  view follows the pointer without a bounds check and clears 0x66cd84,
  0x754fa0 and 0x7167de. 0x77b762 blocks both.
- The pointer on column 0, row 0, row 0x85e774 − 1 or column
  0x762f60 − 1 or beyond scrolls by the edge step. Releasing the
  button clears 0x85e776.
- Home (0xc7) with 0x6df700 set: when the view is more than √500
  from (0x6df700, 0x6df702), 0x66cda4 is cleared to −1, and a cleared
  0x66cda4/6 then stores the current view. The view moves to
  (0x6df700 − 7, 0x6df702 − 6), clamped to zero and to
  127 − view size. End (0xcf) returns to 0x66cda4/6 and clears it.
- 0x852b14 is cleared, 0x4937f0 queues command 5 with the bank
  pointer 0x859520 at +0, 0x773450 at +4 and the view copied before
  the scroll (0x7168ce, 0x71693e) at +8 and +10, unless 2048 commands
  are queued. 0x6df3d4 is then cleared and 0x852b14 set.

### ReDrawRadar

Verified by check-mission-step (0x418115..0x4181bd, ten scenarios).
Port: `radar_pass` and `redraw_radar` in `source/core/mission_step.cpp`.

- 0x418115 records "UpDateReDraws().", "UpDateMapAnim()" (0x41ea90 is a
  bare RET) and "ReDrawRadar().".
- 0x41e0e0 pushes "ReDrawRadar()" on the call trace at 0x4e7358
  (strncpy of 256 into slot 0x507488, then the index advances modulo 64)
  and decrements the index on exit. An SEH frame (handler 0x49c890,
  scope 0x4aa2c8) logs "General Exception Raised." through 0x405060 on
  a fault; the port throws instead.
- With 0x83a3f2 ≤ 0 nothing is drawn: 0x83a3f2 loses the frame time
  0x6df0f8, becomes 1 below −120, and also below −5 while following.
- Otherwise 0x83a3f2 is decremented after drawing. A follow with
  0x78bd70 = −1 falls back to mode 0.
- Mode 1 (following): around the unit's pixel position (dwords +0x18,
  +0x1c, high words) each radar cell (i, j) shows terrain class
  0x8352f0[128b + a], a = (10i + y − 640) >> 5, b = (10j + x − 640) >> 5:
  above 5 is 0x4d, 0 is 0x53, 3 is 0x25, others 0x9f, outside 0x8c.
  When 0x4af678 is positive, two CRT rand draws add (r & 7) to a then
  b, masked to 0..127. Then units 0..0x6e5b38 with team and word +0xc
  set, visible (0x66da10[128(x >> 5) + (y >> 5)] bit 0, unless 0x83e4d0
  is 2), optionally jittered (y first, masked to 0..127) and within
  ±640 pixels, are drawn at ((dx / 10) + 63, (dy / 10) + 63), clamped,
  as a 3 × 3 shape (own 0x4b5b20, other teams 0x4b5b30, indexed
  3 × row + column) in colour 0x4b5b10[((+0x10 << 3) >> 16) / +0x14].
  Both radar grids 0x6e0e80 and 0x85a760 receive every colour.
- Mode 2 (influence): 19 − min(18, Σ 0x78fde0 words of the other teams
  1–6 at (team × 64 + c / 2) × 64 + r / 2); hidden cells show 0x9f on
  0x85a760 unless 0x83e4d0 is 2.
- Mode 0: the map colour 0x7f7e30[128c + r], replaced by
  0x4b0ca0[mark] for a visible mark 0x78bdd0, and kept when 0x83e4d0 is
  2. With v = 0x66da10[128 hi + (lo & 0xfff)] from the packed 0x7633a0
  entry, 0x85a760 gets the colour for odd v other than 5, 0x9f for 0,
  else shade table 55 (0x759fd0); always the colour when 0x83e4d0 is 2.
  Any other 0x668cce value would draw a stale EBP−0x1a colour and is
  rejected by the port.
- Modes 0 and 2 with 0x4af678 positive copy each row r of 0x85a760,
  rotated left by (rand & 0x3f), to row (rand & 0x7f) through the
  remap 0xaa2820, in place. The image contains no writer for 0xaa2820
  (only the three reads at 0x41916c, 0x41c936 and 0x41e837), so it is
  zero in the game and jamming blanks the rows it lands on (inferred).

### Mission triggers

Verified by check-mission-step (0x4181bd..0x41866f). Port:
`objective_pass` in `source/core/mission_step.cpp`.

The mission file's TriggerType1–3 load into 0x70d880, TriggerVal into
0x8040c0, TriggerEffect into 0x70d830 and TriggerData into 0x67fdb0
(0x40367c). Each frame only the first nonzero type is examined:

- 1: holds while any unit 0..0x6e5b38 has team word 99.
- 2: nothing happens here.
- 3: TriggerVal packs left, top, right and bottom tiles from the high
  byte down. Every local unit sets the state to 1, and to 2 when its
  tile (pixel dword >> 21) lies inside, so only the last local unit
  decides; 2 fires.
- 4: fires at once, copies the low word of TriggerData into the
  local team's first two cards (0x75ba20 + 16 × team) and clears the
  effect.
- 5: fires for every local unit whose type has word +0x1c zero in the
  unit table 0x4c0858 (types 13–21 and 44–49), setting bit 3 of its
  dword +0x688. The effect is cleared even when nothing fires.

When the examined trigger has fired, effect 7 sets 0x9e2d84 and effect
4 brings reinforcements: types from row TriggerData of the constant
table 0x4b5668 (six per row; rows 4 and 5 are all −1) spawn through
0x424c20 at the first free land cell (0x8352f0 one, 0x6d3920 zero)
scanning every second column from player 1's start (0x6dd214,
0x6dd254). S106–111 exercise all six rows through command 2. The announcement GameText row 5 is
shown like the budget message (kept while a power-up message shows)
and added to the report ring.

Unless 0x83e4d0 is 2, 0x4185e9 changes visible cells (1) of 0x66da10 to
remembered (5) on every fourth row and column, starting at row
0x6df3b0 & 3 and column (0x6df3b0 & 12) >> 2. 0x41866a marks the
frame again with the same values as 0x417dc0.

### Game speed and updates

Verified by check-mission-step (0x41866f..0x4188e7, through
UpDateBuildings, UpDateVehicles and UpDateEffects; drawing follows in
[Drawing passes](#drawing-passes)). Port:
`update_pass`.

- Word 0x7ffe50 pauses (one while loading, cleared at mission start);
  a paused frame skips to 0x4188ac and then branches to 0x418b2e.
- A positive speed 0x507478 decrements 0x80315e and updates once when
  it reaches zero, reloading it from 0x507478. Zero or a negative speed
  stores −speed in 0x80315e and updates 1 + 0x80315e times (none for
  −32768).
- One update records "UpDateBuildings()." and calls 0x457bf0,
  "UpDateVehicles()." 0x451b00, "UpDateEffects()." 0x45b430, increments
  0x8351d0 and subtracts 0x90a26c from 0x9e2550[team] for teams whose
  0x9d6340 dword is set. The positive path calls from 0x4186cc,
  0x418707 and 0x418742; the other path from 0x4187e3, 0x41881e and
  0x418859. The positive path reads 0x507478 before the increment and
  reloads 0x80315e after it; the subtraction runs after every update.
  UpDateBuildings and UpDateVehicles are ported (below), UpDateEffects
  as `ObjectWorld::update`. ObjectWorld keeps its own copies of
  0x804310 (`last`) and the camera 0x7168ce/0x71693e; `update_pass`
  copies them in before the call and 0x804310 back after it.
- ReDrawArea 0x41e900 records "ReDrawArea()." in the call trace
  0x4e7358 around its marking, also when object release 0x4215d0 calls
  it (0x42162f). `ObjectWorld::mark_rectangle` does so when
  `ObjectWorld::calls` points at the mission loop.
- 0x4188ac marks the frame, sets 0x4d858c to 14, clears the draw list
  count 0x77b4d8 and sets 0x4d8580 when word 0x5474a0 exceeds one.
- 0x45b430 walks object slots 0..0x804310: a slot with a positive delay
  (+0xac) waits on its unit (+0x90) or building (+0x94) and counts down
  by the frame time, then starts its sound (0x4c174c[kind]) through
  0x416e20; a slot without delay calls its handler pointer at +0x9c.
  Missing owners remove the slot through 0x4215d0.

### UpDateBuildings

0x457bf0..0x458a0f, verified by check-mission-step. Port:
`update_buildings`. It enters "UpDateBuildings()." in the call trace
and leaves at once when word 0x83a402 is negative. Building rows are
0xe0 bytes at 0x805df0: +0 team, +4 type, +8 alive, +0xc countdown for
rows with team zero, +0x10 side, +0x18..+0x24 x, y, width, height,
+0x54 hit points (16.16), +0x58 maximum, +0x5c repair count, +0x60
repair timer, +0x64 hit points last pass, +0x68 state (1 building,
5 mine being dug), +0x6c build time, +0x94 callback, +0xb4 revealed,
+0xdc a timer (high word kind, low word count). Table rows are 516
bytes from 0x4bb7b8 (`GameTables::buildings`).

1. Clear 0x85e778 and 0x78fdd4 (local power used and produced) and,
   per team, words 0x763380 and 0x6683d0, dwords 0x754f80 and
   0x66d3d0, and word 0x834fa0.
2. For each live row (team and +8 nonzero): with cheat word 0x6df138
   set, local rows get full hit points. Rows in state 1 stop here.
   Others add table +0x18 to used and +0x1a to produced; a positive
   shield count 0x70db60[team] adds (produced / 2) × count, in 16-bit
   arithmetic. A type 17 row in state 5 adds 25 to used and marks a
   dig. Type 9 counts in 0x834fa0. The local team's totals go to
   0x85e778/0x78fdd4 as well.
3. If the local team uses more than it produces, 0x803c40 ≥ 1 and bit
   8 of 0x6df3b0 is clear, 0x41fcd0 posts row 39 with base 0xb4.
4. For each mine being dug, rows and units within 128 (0x429cd0 on
   word arguments: the larger difference plus a quarter of the
   smaller) of its centre ((x, y) × 32 + 16) are revealed: building
   +0xb4 and unit +0x650 become 1. A building is measured from
   x × 32 + width × 32 / 2; a unit from its +0x18/+0x1c high words.
5. For each row, re-reading the count: a positive +0xc on a row with
   team zero counts down. Live rows set 0x7733fe to the team's excess
   use. A kind 2 timer calls the callback (from 0x4581dd) in state 2;
   a kind 3 timer skips the row entirely on even frames. Each row then
   records "(*Buildings[i].update)(i)" and calls its callback (0x458275).
   Leaving state 1 adds to 0x834a80[team × 80 + type], stores the row
   in 0x852b20 if that slot is 0xffff, and copies profile words
   0x70db80 and 0x83a350 masked by depend.dat (0x716d80) and
   vdepend.dat (0x8532e0) rows into 0x754fb0 and 0x6683f0.
6. Repair (+0x5c, not for types 6 and 17 or at zero hit points): the
   timer falls by the frame time, three times under a repair card
   (0x9d5a70[team] > 0), clamps at 18, and at zero or below adds 18.
   With at least 10 credits it adds (0x4bb7c0 / 375) << 16 hit
   points, using the HQ's table value for every type, and charges 10
   unless the row is full. Without credits it stops and posts row 40
   (0x41fa90, 120 frames) when the team is 0x75ba10.
7. At zero hit points: building 0x66d418 sets 0x4c1dac; a local mine
   (type 3) posts "Mine Depleted." and plays sample 7, other local
   types except 6 play sample 1; a row with +8 set goes to 0x42ccc0
   (see [demolition](#demolition-and-team-exit)).
8. Crossing half the maximum hit points lays new tiles through
   0x41e900 ("ReDrawArea()."). Down: the word at table
   +0x1c8 + 2 × side; up: table +0x38 + 200 × side; both only when the
   +0x1c8 word is nonzero. Rows advance by 10, or 20 for tiles
   0xbf9..0xd42 and for type 15, whose upward tiles also start from
   the +0x1c8 word. Finally +0x64 = +0x54.

Callback 0x458a10 (types 7, 15, 20, 21) counts a row in state 1 down
by the frame time, then clears the state and, for the local team, sets
0x83a400 to 3, posts row 41 (0x41fa90, 80 frames) and plays sample 22.
The factory callback is covered below. Other branches need separate
campaign checks. 0x41fa90 copies the text
into 0x6df1b0 (strncpy 500), sets 0x773408, 0x805a54 and 0x4b5b3c to
the duration and 0x4b5b40 to 15, and clears 0x79fde4, or for five
frames or fewer sets 0x4b5b40 to 0 and 0x79fde4 to 9999. 0x41fcd0 is
the message-line post already used by the economy pass.

### Ground movement

Verified by [check-ground-motion](qemu-probe.md#ground-motion-comparison)
and both first missions. Orders 1 and 2 enter at 0x455a2c and 0x455c53.
0x45670a selects a path and order 6 calls 0x44e8d0 (FPO 5,360 bytes,
44 local bytes, one dword parameter). The unit's speed is the dword
at rule +0x24 plus its signed word +0xae shifted by 13. At 65536 or
above, only the fallthrough to 0x44f5e1 allows the second pass.

- The cell cursor at +0xf8 selects words at +0xfa and +0x352.
  The additional read at 0x44ecfb can extend into the next unit.
  The current cell and error live at +0xe2, +0xe4 and +0xf6.
- 0x44eff4 and 0x44f108 mask the hull and turret to 0x3ff000.
  Rule +0x28 of −1 snaps the hull and type 19 turret. The turn loop
  leaves its tick count at 0x6dd174. The two 8-way step tables at
  0x4af638 and 0x4af658 match 0x4b9e48 and 0x4b9e68. 0x4463a0
  returns bits 16..47 of the signed product before any extra halving.
- 0x44fb70 tests the next X itself and current Y minus goal Y. X=0
  can issue order 666 or restart the search. A blocking hostile wall
  can trigger a new order through 0x423f70. The weapon call in the
  moving attack path at 0x44f468 belongs to 3.3.

### Ground path search

Verified by [check-ground-path](qemu-probe.md#ground-path-comparison).
0x454d20 (FPO 8,256 bytes, four parameter bytes) switches on +0x62.
Orders 1 and 2 initialize the path record at +0xd4. Order 5 calls
0x438fb0 with a pointer to that record and the unit id. The unconditional
store at 0x438fc4 sets +0xd8 to 1. Its callee 0x439a00 ends at 0x43a574.

1. Phase 1 claims the first of 13 free rows at 0x6e75c0, stride 0x2ef4.
   Index −1 at row offset zero means free. The active value is the
   inclusive last candidate index. A full pool sets phase zero. New
   searches seed the packed coordinate at +2, dword score at +0xbbc
   and word cost at +0x232c. Reuse preserves old bytes elsewhere.
2. Phase 2 takes up to 15 steps per call. Neighbours at 0x4b66e0
   and 0x4b6700 go north, east, south, west, then the diagonals.
   Skip already-seen cells and friendly mines. Moving units, order 5,
   the target and overrun candidates can be crossed. The targeted
   building's footprint counts as open. For states 6 and 9 the other
   teams' signed 0x78fde0 influence adds to cost and fourfold to score.
   0x43a3df chooses the first unsigned score strictly below 29998 and
   writes 30010 there. At index 1492 the alternate scan excludes the
   last candidate and uses 30020. It can accept a partial path.
3. Phase 666 traces back by **cost** from the goal. Equal costs keep
   the first neighbour. At 299 entries the search fails with 9999.
   On success 0x439d6a reverses X and Y separately at unit +0xfa and
   +0x352, stores phase 3 and releases the row. +0x5aa is the length.
   Phase 3 at 0x456b5e chooses the first waypoint or skips the origin
   and switches to order 6.

### Effect motion and shaded spans

Verified by `check-effect-motion` and `check-campaign-loop`. At 0x458f20
building type 15 can create effect 1 during building updates. Copying
0x804310 into the object view after this point lost the new slot on B3
frame 12. The view now spans both building and object updates. 0x45bcd0
releases the slot after frame 27. 0x42e340 only checks coordinates.

At 0x45d0e0 types 12 and 30 consume four effects table entries on the
first update. For type 30 the divisor is overwritten with three. Drag
uses signed division by 32 toward zero. The objects bounce and after age
30 run through frame 19. At 0x45d340 type 13 moves even after release.

G7 first differed at (9,414) on frame 3. 0x4996b3 writes the clipped
span into the descriptor at +0xa5c and +0x125c. 0x499719 blends a pair
before testing the count. A one-pixel span uses the previous second
colour. When x + length is zero both words survive. Fog at 0x496a8d
also writes this buffer. The observed word was 44373, previously 54938.
B2 frame 2 at (53,39) was 64288, previously 1119. Radar colours at
0x41ebcc, 0x41e70a and 0x42df3d come from the current 0x4b0ca0 after
side assignment.

### Emplacements

Verified from 0x45a520 (FPO 2,976 bytes, 40 local and four parameter
bytes). Action zero at 0x45a55c sets the bank and frame before testing
power. Type 10 uses 0x71669c on side zero and clears +0x3c on side one.
Type 22 uses 0x753430 or 0x753418. DrawBuildings copies +0x3c to +0x40.

1. Once per eight iterations, an empty +0x8c scans the units, keeping the
   **last** equally close target. Exclude distances ≤34 or above building
   rule +0x22. A unit with +0x654 above 120 requires 0x9094c0 for the
   owning team. An existing target can move inside the lower bound.
2. With no target, alternate ten steps either side of the angle away from
   the team's center. At 0x45a7cb turn from the difference of +0xc4 and
   +0xc8. On the tracking path 0x45aa84 takes the **distance** from
   ESP+0x10 for this calculation. Side one snaps to the desired angle.
   0x429c50 sign-extends the two words for the same 0x402300 used by sound.
3. 0x45ab5f adds rule +0x24 and a main table draw masked by 15 to the
   remaining timer. Use the word at rule +0x20, except type 10 on side
   one uses effect 39. The two calls at 0x45abd0 and 0x45ace2 start at
   (X+1,Y+1) in cells with velocity from the 256-way table. Divide both
   target and origin Y by two separately before taking the difference.
   Only the first slot gets +0xb8, +0xbc and +0xc0. If the second call
   returns −1 the original stores velocity at 0x71b230 and 0x71b234 and
   angle at 0x71b248. These three writes have dedicated bounded storage.
4. When +0xd8 is zero and the target is local, 0x45ad9d reveals cells
   from the scaled 11×11 mask, adds the light byte with word wrap before
   the 254 cap and refreshes the radar through 0x77b770.

### Building service

Verified at 0x458b40 (FPO 720 bytes, four local and four parameter
bytes). With sufficient power, examine units from 0x6df3b0 & 7 through
the inclusive high index in steps of eight. Use 16.16 positions shifted
right 21. Type 12 requires a nonzero word at unit rule +0x1c. Type 8
requires zero there, tests unit +0x656 below 900 and includes the row
just south of the footprint. For damaged units on the same team, the
minimum balances are 10 and 1 respectively, the debits 30 and 4, and
the healing 30 and 24. Orders 2 and 3 are cleared. Clamp health after
the debit. Credits can become negative even on a one-point repair.

### Factory production

Verified by [check-production](qemu-probe.md#factory-comparison). The
0x459a80 FPO row spans 2,416 bytes with one dword argument. Action
+0x68 = 2 uses the type at +0xa4 and countdown at +0x6c. The first
cash comparison reads only the base price. A shortage sets action 904,
which returns to action 2 on the first affordable update. While power
is low only ticks divisible by eight decrement the timer.

* 0x459bd2..0x459fc8 charges type 26 at base price. Types 27..32 buy
  one of six upgrades below level five. The price multiplier comes
  from 0x4b97c8, doubling at each level. At five, execution falls
  through to the production path. Type 12 arms the last empty friendly
  silo (type 16) and increments 0x71b330[team].
* 0x45a0bc calls 0x4245c0 with building index and unit radius. The
  first forty offsets from 0x4b0c00 and 0x4b0c50 accept terrain 1
  with occupancy byte zero. On exhaustion, OR 0x20 at 0x424715 forces
  the default scan before the four edges. Each candidate tests terrain
  1 or 2 at its center and the four axial radius offsets. Zero result
  posts row 55 for 120 frames to the local player.
* 0x45a183 copies rally coordinates +0xac/+0xb0 and quantity +0xa8 to
  0x4b5bb0..0x4b5bb8. The call at 0x45a1c2 can queue command 2.
  The caller clears the action, redraws the footprint and decrements
  quantity even when the unit cap prevented allocation. A repeat issues
  order 2 followed by order 999 if there was a rally point. Building
  type 11 maps types 39, 40, 41 to power-ups 12, 1, 2 for team 9991.

### UpDateVehicles

0x451b00..0x452f07, verified by check-mission-step. Port:
`update_vehicles`. Unit rows are 0x6d0 bytes at 0x67fe10; table rows
76 bytes at 0x4c0858 (`GameTables::units`). It enters
"UpDateVehicles()." and clears 0x804320 (units carrying, per team).
The local array EBP−0x2b8 marks vents near units, one dword per vent
(0xa236a0 vents, `mission.objects.indoor_*`). When 0x6df0f2 is zero
it clears the influence sum 0x79dde0 and increments 0x6df0f2. A
negative 0x6e5b38 leaves at once. Counters 0x9094c0, 0x92ab00 and
0x90a240 fall by one per team, floored at zero. Then for each unit,
re-reading 0x6e5b38:

1. A positive +8 counts down on rows with team zero; rows without
   team or +0xc are skipped. Teams from 90 up count as 7.
2. +0x66e falls by the frame time, floored at zero. Flag 0x10 of
   +0x688 on a unit at rest counts in 0x9094c0. Flag 8 clears +0x654.
   Table word +0x1c zero turns states 5 and 8 at +0x6e into 4 and 7.
3. Each set bit of +0x688 with a positive word counter at
   +0x68c + 2 × bit counts down; at zero the bit clears. Bits 5 and 15
   reset +0x14 to table +0xa + 2 × +0xae; bit 15 always, bit 5 only
   downwards, set +0x10 to it. Bit 16 clears +0x652.
4. Units not of team 0x75ba10 attacking (+0x62 = 3) a building of that
   team set 0x8464ec to 1 when it was 0 or 3; 0x7733f8 is cleared.
   +0x6cc ends orders 2 and 3, clears +0x94 and costs 0x8000 hit
   points. Type 17 heals 0x2000 up to +0x14. A repair card
   (0x9d5a70) costs 0x280.
5. Every fourth pass per unit ((0x6df0f2 ^ i) & 3 = 0), units of team
   0x6df0f0 carrying effect +0x94 add (effect +0xc + 0x18000) >> 16 to
   0x79dde0 over a square of half-size ((+0x92 − 16) >> 5) / 2 around
   their position / 2 (64 × 64 words). The cheat word 0x6df138 heals
   local units. Carriers count in 0x804320. +0x672 counts down.
6. +0x9a = +0x98, then the reload counter +0x98 falls by the frame
   time (not on three of four frames with flag 0x200), again when
   (0x6df3b0 & 7) < +0xae − 2, again with flag 2, and by one more
   than the frame time with flag 0x400; a repair card caps it at 8.
7. Cells within ((table +6 >> 5) + 1) / 2 + 2 of the unit holding
   i + 1 in 0x6d3920 or 0x83a4d0 are cleared.
8. The first unit per pass that attacks a local building while
   carrying raises the alarm: when 0x4b97e8 ≤ 0 and 0x9094ac = −1,
   0x9094ac and 0x90a9c0 become 0 and row 34 goes to the report ring
   (0x41fff0; multiplayer formats row 35 and is unported at
   0x452366); then sample 9 and row 36 on the message line (base
   0xc8). 0x4b97e8 becomes 3000 either way.
9. +0x8c = 1 with a queued order at +0x78 frees row +0xd6 of 0x6e75c0
   (first word 0xffff) and copies +0x78..+0x80 into +0x62, +0x40,
   +0x42, +0x46 and +0x48. +0x676 rises towards +0x678 every 128
   frames while +0x674 is set. On terrain 3 vents within 5 cells are
   marked.
10. The callback at +0xc8 (unit table +0x3c) runs once more first with
    flag 1, once more with flag 0x400, then after recording
    "(*Vehicles[i].update)(i)"; never with flag 0x8000 or on three of
    four frames with flag 0x200. The port ports 0x452f10 (types 12,
    26–32, 39–41: clear +0x648/+0x64c) and 0x457520 (type 11: nothing)
    and surfaces the others at 0x4525bf.
11. +0x66a = 4 (the original compares six saved values first, each
    setting 4). Units of team 0x75ba10, attacking, or targeted from
    +0xa0 by that team reveal an 11 × 11 × 0x6cc850 square with mask
    table +0x12 (+1 at rest, at most 16): new cells redraw a 3 × 3
    area, 0x66da10 takes the mask, light 0x672d80 rises by
    0x4bb738[b × 11 + a] >> 3 up to 0xfe, and 0x85a760 copies
    0x6e0e80 at the inverse-mapped cell.
12. +0x648 counts time at order 0. Units with table word +0x1c lose
    altitude +0x38 at a third of their hit points. At zero hit points
    a local unit plays sample 24 and posts row 37 (status, 180
    frames) or "Ore Carier Destroyed." for types 0 and 1, then
    0x42d420 (see [unit removal](#unit-removal)). Otherwise the
    unit claims its cell (ground 0x6d3920, also x ± 1 with table word
    +0x1c; air 0x83a4d0) and the cell ahead by its velocity signs,
    and live units clear +0xa0/+0xa2.

Afterwards 0x4b97e8 falls by the frame time (floor 0, capped at 1000
without an alarm this pass). The fifth pass copies 0x79dde0 into
0x78fde0 slot 0x6df0f0, which cycles 1..6. On terrain 3 each vent's
overlay heat (high byte of 0x84a500) rises (near) or falls by one
every 3 frames of time, with sample 62 or 63 on channel 6 at 0 and 31,
and a 4 × 4 redraw.

### Drawing passes

Verified by check-mission-step (0x4188e7..0x418b2e). Port: `draw_pass`.
A paused frame (0x7ffe50) skips all of it. 0x41eab0 (DrawBuildings),
"DrawVehicles()." 0x426410, "DrawEffects()." 0x42de70 and
"DrawBits()." 0x4303f0 run in that order. Then 0x4189a2 clears
0x4d857c and, when the step argument (EBP+8) is zero, jumps to
0x418b06. Otherwise it records "SortDrawList()." and selection-sorts
the indices 0x6729c0 by y (0x754bf0, sign-extended) and then x
(0x7534d0, 16-bit): each pass moves the last-found largest to the end,
keeping the earliest of equal keys. "DrawSortedDrawList()." and
0x431040 follow, then 0x493840 queues command 6 with the fog bank
0x763370 at +0 and the light grid address 0x672d80 at +4. Both paths
then call 0x4259d0, set 0x4d858c to 0x1f and 0x4d8580 to 0, call
UpDateVisible 0x41ded0 and set 0x4d858c to 0xe. The paused branch
joins at 0x418b2e (0x4011a0, `mark_frame`).

UpDateVisible 0x41ded0 (`update_visible`) pushes "UpDateVisible()" on
the call trace 0x4e7358 and queues command 11 (0, 0, 0x280, 0x1e0). It
decrements every nonzero 0x70e620 cell from the camera (0x7168ce,
0x71693e) to the camera plus the view size (0x80315c, 0x7166a4), each
end capped at 0x80; the scroll keeps the camera within 128 minus the
view, so the cap is not reached. When the terrain word 0x70db34 is not
3, 0x4af7a4 + 40 < 0x753414 (unsigned, so the sum wraps) and 0x83e4d0
is not 2, it stores 0x753414 in 0x4af7a4 and walks the 0x4000 light
words at 0x672d80: values 1..0xfe drop by one, and a zero clears the
word and the 0x66da10 cell. It pops the call trace. Its SEH handler
copies the exception code to 0x4e7354 and prints "General Exception
Raised." through 0x405060.

DrawBuildings returns when word 0x83a402 is negative. It queues a
bottom command for (0x7166a4 << 5) + 0x85e768, then for each live row
(+0 team and +8):

- +0x98 counts radar stamps when 0x668cce is zero: every cell of the
  footprint writes the team colour 0x4b0ca0[team] into 0x6e0e80 at the
  inverse-mapped cell, and 0x85a760 gets the colour when the
  visibility mask is odd and not 5, 0x9f when it is zero, and shade
  table 55 of the ground colour 0x7f7e30 otherwise.
- +0x9c counts restores of a destroyed row (+0x54 ≤ 0): the same cells
  take the ground colour (zero instead of 0x9f), skipped when
  0x668cce is set, and 0x78bdd0 is cleared regardless.
- A sprite +0x3c draws frame +0x44 at +0x48/+0x4c minus the camera
  when it is on screen: map tiles (bank 0x859520, through 0x4932f0) from 0, other banks
  (0x493920) from −80; both queue type-1 commands. A drawn sprite marks (x − 1, y − 1, w + 1, h + 1); +0x40
  keeps the last sprite, and a row whose sprite went away marks
  (x − 1, y − 1, w + 3, h + 1) once.
- Rows other than type 6 with hit points at most a third of +0x58
  (16.16) smoke: effect 26 at (i & 15) + w × 16 − 7 (−12 more for type
  2), (px & 15) + h × 16 − 15 when rand & 7 exceeds 3; at a quarter a
  second puff at (py & 15) + w × 32 / 3 + 26 on both axes unless the
  footprint is at most 64 wide and either at most 64 tall or a second
  draw gives rand & 7 ≤ 3.

DrawVehicles sets 0x4af900 to 999, fills 0x71a170 with 0..179 and
0x66d620 with the row addresses 0x67fe10 + i × 0x6d0, bubble-sorts the
first 0x6e5b38 + 1 entries by +0x38 (a swap only when the next is
strictly lower) and queues a bottom command. Live units clear +0x65c;
those on screen with +0x66a nonzero are listed as kind 1 at their
pixel position, y raised by +0x668 / 2 except type 20, and count
+0x66a down.

DrawEffects 0x42de70 walks the object slots up to 0x804310 (the port
is `ObjectWorld::collect`). A type 16 object outside radar mode
(0x668cce zero) plots a radar dot on a seen cell when 0x71a2d8 shows
the radar: colour (owner & 0xff00) | 0x4b0ca0[owner] at the inverse
position plus 0x66cdc8/0x66d194. Slots with +0x98 are listed as kind
0 (y + 96 for type 19, + 640 for types 28 and 44); others without
delay plot pixels inside the view through 0x493700 (x and y at least
0, below 0x27f and 0x1df; colour at +14, type 3): type 30 up to four
sparks by i & 1, i & 3 and i & 7, others colour +0x30 at the height
+0x5c >> 18, then mark the cell. With 0x5474a0 = 3 every non-30
object also gets marker pixel 0x13.

DrawBits 0x4303f0 lists overlay cells 0x84a500 for columns −3..width
+ 2 and rows −3..height + 3 around the camera, skipping cells outside
the map. Each entry is kind 2 with index −1 and stores the screen
position (0x805a60, 0x8056d0), size + 32 (0x753860, 0x7554d0), sort
position (cell × 32 + 16, cell × 32 + 48 in 0x7534d0/0x754bf0), frame
0x804340 and bank 0x70dc30. A low byte 0xff on terrain 3 is a vent:
bank slot 8, frame the heat (high byte), at x + 4. Other nonzero
bytes give frame low − 1 from slot 0 with the terrain's sizes, offset
by bits 12–15 × 2 and 8–11 × 2 and centered on the cell bottom; on
terrain 3, frame 152 is the fan (slot 10, frame 0x6df3b0 & 7, sort y
− 500), elsewhere frames 1–12 use slot 9 (frame − 2) and later ones
slot 7 (frame − 14). Terrain 3 cells other than vents and the fan,
and every slot 9 cell, add a second entry with index −2 and the next
frame. 0x430ab0 writes only index and kind and only below 450
entries; DrawBits writes its arrays and counts regardless (the port
throws at 0x430634 instead of overrunning).

DrawSortedDrawList 0x431040..0x4321e5 (`draw_sorted`) queues a bottom
command, sets 0x4d857c to 1 and walks the sorted list:

- Kind 0 (object): with +0x98 set, a live slot calls its draw callback
  +0xa0 and, except types 11, 32 and 4, marks the area of
  `ObjectWorld::mark_cells`; a slot whose +0x98 is still set is done.
  Otherwise a live slot plots pixel +0x30 inside the view (and with
  0x5474a0 = 3 pixel 0x10 at the ground, tested against the view size
  after adding the origin) and marks one column.
- Kind 1 (unit): sets 0x4d8580 for its draw callback (local team: one
  when 0x5474a0 is not 2 and 0x66cd60 is 1; others: 0x5474a0 > 1; one
  whenever 0x66cd60 is 4). With 0x803c40 > 1 or mode 0x719fa4 set it
  queues a colour command 13 (0x4930d0) only when 0x803c40 > 1 or the
  mode is 1: (team & 7) + (+4 & 1) × 8, using +0x26 instead of the team
  when flag 0x2000 of +0x688 and +0x26 are set, unless the unit is
  local and 0x6df3b0 & 8 is clear. Then it clears +0x65c, calls
  0x425820 and the draw callback +0xcc for live units, queues colour
  0, and health bars from 0x431449 when the team is 1–6
  and +0xc and +0x65c are set. It stores +0x18 >> 16 in 0x9d6880,
  +0x1c >> 16 in 0x9d65b0 and ((+0x50 & 0xffff0000) << 8) | (int16
  +0x656) | (+0x34 & 0xff0000) in 0x9d6010, and sets 0x4d8580 to
  0x5474a0 > 1.
- Kind 2 (overlay): command 4 (0x493790) for index −2, else command 1
  (0x493970), and a second command 4 with frame 1 for the capital bank
  0x853024 when 0x753854 is 1.

It then clears 0x4d857c, walks units 0..0x6e5b38 (markers for live
units with +0x65c at 0x431993), sets +0xb8 of building rows
0..0x83a402 to −1 and, when 0x66d418 is a live building and 0x834f90
is 1, draws its selection at 0x431e7c with 0x430e90, sprintf
0x49c430 and text 0x4945a0.

The unit callbacks +0xcc come from vehicle table +0x40: 0x426f20 and
0x4287f0 are a bare RET. `check-unit-draw` compares the dispatch
at 0x4313fa across all 44 types in `unit_draw.cpp`. 0x425820 leaves
at once unless +0x65c is set. 0x4313dd has just cleared it.
Beyond that test it emits smoke (effect 26) from
damaged units or calls the empty 0x494990 and 0x494970. Object draw
callback 0x42ea30 (types 13 and 26) offsets the position by the
camera, +0x5c >> 13 and one, raises type 26 frames to 4, and returns
outside (−32..(width + 1) × 32) or for type 26; type 13 draws from
the bank its +0x98 points at with command 1 at (x − 22, y − 17) on
terrain 3, (x − 6, y − 10) with 0x5474a0 below 2, else command 7
(0x4939c0). `ObjectWorld::bank_variables` resolves those bank
addresses. Commands 4, 6 (0x493840), 7 and 13 share the 28-byte layout
of command 1.

0x4259d0 (`lights`) fills the light list 0x9e0c10: 32-byte entries
(+0 x, +4 y relative to the camera in pixels, +8 kind, +0xc, +0x10,
+0x14) with the count 0x4b5664 capped at 199 and an x of −1 after the
last. Sources must lie within 14 cells of the view centre (half the
view size, truncated, plus the camera) on both axes.

1. While 0x4b5c20 still holds its initial 30, the 64 dwords at
   0x4b5c20 and the 64 at 0x4b5d20 each grow by half (truncating). The
   loop runs eight rows of eight without resetting its index.
2. A positive 0x4afbb4 counts down; at zero 0x66cd60 takes the low
   word of 0x9094b0, the 768-byte palette behind 0x66cd44 is shifted
   right and back left by two (clearing the low bits) around the empty
   0x494ac0, and 0x6df3d4 is set.
3. Command 18 (0x493110) gets 6 when 0x66cd60 is 2 or 3, else 0, and
   16. In those variants every building row 0..0x83a402 draws rand
   0x49c540 and live rows other than types 6 and 14 add a light at
   their centre (0x20, 0x3c, 0x1c).
4. On even 0x6df3b0 the three clouds (0x4b5bc0/0x4b5bd8) move by their
   velocities (0x4b5bf0/0x4b5c08), each axis reversing outside
   −192..0x10c0.
5. In variants 2 and 3 every unit row 0..0x6e5b38 draws rand & 3; live
   local units with +0x65c add a light (0x20, 0x30, 0x18 − r) and mark
   a 3 × 3 area.
6. Objects 0..0x804310 that are live and not delayed: type 29 with
   +0x8c in 0..7 overwrites light 0 with a view-wide kind 2 light
   (4 − |phase − 3|) and makes the count at least one; any type 29 ends
   the object pass. Near types 11 and 4 draw rand, queue command 99
   (0x4932a0) from the boom bank 0x66cdc0 with frame min(+0x30, 75) / 2
   below 24 at (x − 64, y − 80), and mark 4 × 4. Near types 2, 39 and
   35 draw rand & 1, and type 35 queues command 15 (0x493340) with (r +
   8, 8 − r, 7). Near type 3 draws rand and queues (8, max(10 − a, 0),
   2); type 41 queues (17, clamp(30 − a, 0, 12), 5) without rand.
7. Live units with +0x9c set, other than type 37, clear it and add a
   light at its high and low words (0x20, 0x2a, 0x24) when +0x65c is
   set.

In the empty-callback fixture no callback clears +0x98. The unit
lights at 0x4259d0 need +0x65c. The 199 cap needs more light sources
than that fixture provides. S101–105 exercise the status posts at
0x417de6. The separate unit draw and particle checks run their own
callbacks.

### UpDateBuildingPanel

Verified by check-mission-step (0x418b2e..0x418b78), except the paths
listed below; suite 38/38 without warnings (`build/panel-suite.log`). Port: `panel_pass` and `update_building_panel`.

0x418b2e calls 0x4011a0 (`mark_frame`), records
"UpDateBuildingPanel()." in the history 0x4f7358, sets 0x4d858c to 0xe
and calls 0x41f090, which pushes the same name on the call trace
0x4e7358. It sets 0x4c1dac to one and tests it, so it always sets
0x8464e0 to −1, queues command 12 (0x493b00) with bank 0x719fa0 at (0,
0x7166a4 << 5), decrements 0x4c1dac and clears 0x8464e0.

From x = 0x7733b2 at y = 0x7733ae: on terrain 3, when the followed
unit 0x78bd70 is local and has +0xc, three bank 0x803438 icons (frames
2, 1, 0) 0x34 apart. Elsewhere, for the seven building types at
0x4aa268 (0, 5, 9, 13, 19, 11, 18) of team 0x75ba10 with a word in
0x834a80 and a row in 0x852b20: a bank 0x6ce120 icon (frames 1, 11, 0,
13, 8, 9, 14 from 0x4aa278), a command 7 frame from 0x7733a0, and for
rows in state +0x68 2, 4 or 0x388 the bar 0x4654b0 of +0x70 − +0x6c
out of +0x70; states 4 and 0x388 add GameText row 276 (0x8645a0) at
x + 10. The bar clamps the value to [0, max], needs max > 0 and y at
most 0x85e774 − 13, and for h = 0x30 − 48 v / max (truncating) in 1..48
queues a command 7 frame and command 14 (0x4935e0: x − h + 0x32, y + 2,
h by 6, colour 0x9d), which drops boxes reaching x 0x27f or y 0x1df.

Four buttons 0x9d5aa0 at x 7 + 9 i, y (0x7166a4 << 5) + 0x30 react to
a press (0x7167de) inside their 8 × 8 area when 0x716d70 of the player
is not −1 and the terrain is not 3: button 0 goes from 0 to 1; a
button in state 1 goes to 2 and sets the next to 1, and button 3 then
calls 0x424c20 with type 166 (S112). Each press plays sample 0x859614 through
0x46f720 when sound is enabled. Buttons draw bank 0x83a340
frames 3, 4 and 0 for states 0, 1 and 2.

ReDrawArea marks (0x7168ce + 14, 0x71693e, 6, 2). Option 0x5474a0
above one queues the 0x6724a4 frame as command 9, else command 1, at
(0x1c6, 0); a positive 0x90a240 adds the command 10 frame (0x493550)
(0x1ca, 0x33)–(0x26c, 0x56). Five slots 0x20 apart from x 0x1cc show
0x75ba20 of the player (frame v, less one from 25, or 0x6df3b0 & 15
while 0x92ab00 is set, also for empty slots) as command 9 at y 2. With
0x4c1dd4 at −1 and the mouse in [x, x + 0x1f) × [2, 0x24] the tooltip
is GameText 211 + v (377 + v from 25; 0x4afae0) or row 423 while busy,
at (0x1d0, 0x25), and a left button with 0x7fbe44 at −1, not busy and
0x77b762 not 5 sets 0x7fbe44 to the slot and 0x9e2574 to the player.
Every slot decrements a positive 0x90a240, so it counts down by up to
five a frame, and then shows the queue of player 0x9d62e0 at y 0x34
with its tooltip (needs 0x9d49d0) at y 0x57.

Finally the side icon from 0x9d5a68 − 4 k for k = 0x835260 of the
player up to 5, frame 0x4af82c, at (0x50, (0x7166a4 << 5) + 0x18);
0x4af82c advances modulo 32. The mouse over [0x50, 0x70) × [h + 0x18,
h + 0x38] prints sprintf(GameText 277, k) into 0x90a9d0 at (4, h −
0x29) and GameText 197 + k (0x4baee8) at (4, (0x7166a4 − 1) << 5), and
marks (0x7168ce, 0x7166a4 + 0x71693e − 2, 5, 2).

Text 0x4945a0 (string, bank, x, y): a y above 5000 selects the large
font (y − 5000). The colour is 15 − ((x & 0x3c00) >> 10) and the pen
starts at x & 0x3ff. The loop processes the first byte before testing
it, so an empty string reads the byte after its terminator. Glyph words
come from 0x4d7df8 (small) or 0x4d81f8 (large); a large space adds 8.
'(' and ')' toggle an offset of 0x28 on the glyph index and draw
nothing; bytes 0xcc..0xcf and 0xec..0xef move the pen back 2. Glyphs
below zero or 255 draw nothing. Inside 0 ≤ pen < 0x280 a colour of 15
queues command 9 (large: after a command 4 shadow at +2, +2) and other
colours command 100 with the colour at +14, at y − (glyph >> 8). The
small advance is the signed byte at 0x4d7ff8 by character, the large
one the word at 0x4d83f8 indexed by the glyph index as modified.

Not covered by the probe: button 3 (0x424c20), sound, a panel bar row
outside the eight modelled building rows, the large font and coloured
text (this routine passes neither), and a pen past 0x27f.

### Local player placement (0x418b78..0x4190bc)

Verified by check-mission-step; `local_player_pass` in
`source/core/mission_step.cpp`.

- 0x7ffe50 nonzero jumps to 0x4190bc. 0x9e2d84 nonzero, or the local
  team's dword at 0x9d6310, jumps to 0x41903f.
- Otherwise the call trace records "UpDateLocalPlayer()." (0x4b7e44)
  and 0x8564e0 is cleared. With no pick (0x7fbe44 = −1): paused
  (0x66d3a0) goes to 0x419049 keeping the pick; else, with 0x803c40 > 1
  or mode 0x719fa4 = 1, 0x4930d0 remaps with team + 8 × 0x6df140[team],
  then UpDateLocalPlayer 0x45f3a0 and 0x4930d0(0) run, and 0x419049.
- With a pick and 0x66cd84 (left button) set, the drag continues
  (0x419049, pick kept). On release, v = word 0x75ba20[pick +
  8 × 0x9e2574]:
  - 0x1b or 0x31 (area orders): target 1.
  - 0x10, 0x28, 0x29, 0x2f, 0x30: the last building row 0..0x83a402
    with +0, +8 and +4 nonzero whose cell box ((+0x18 − 0x7168ce) << 5
    up to (+0x20 + +0x18 − 0x7168ce) << 5, likewise y with +0x1c/+0x24
    and 0x71693e) contains the cursor (0x66d3f0, 0x66d3f2), inclusive.
  - Otherwise the unit 0..0x6e5b38 with +0, +0xc and +0x65c nonzero
    whose screen box +0x65e/+0x660/+0x662/+0x664 contains the cursor,
    taking the largest bottom (ties go to the later unit).
  - A cursor in [0x1cc, 0x26c) × [0x12, 0x34) cancels the target.
- No target: 0x41903f clears the pick. For an area order a square of
  16 (0x1b) or 32 (0x31) cells around the cursor cell, offset by half
  the size, runs over cells 0 < x, y < 128: a light word 0x672d80 of at
  most 0xfe becomes 0xfe with 0x66da10 = 3, and 0x85a760[i] =
  0x6e0e80[i] for i = (low 12 bits) × 128 + signed high word of
  0x77b770[cell]. The target becomes 0.
- 0x418f58 clears the 38-byte command 0x773410 (`rep stosl` × 9,
  `stosw`), sets 0x9e2d80 = 0x26, word 0 = pick << 12 | (v + 0x384) and
  word 2 = (target & 0xfff) | 0x9e2574 << 12. Unless the ring is full
  ((0x66ccf0 + 2) & 63 = 0x834f94), entry 0x66ccf0 of 0x671a20 (42
  bytes) gets tag 0xb and the 38 bytes, the head advances mod 64,
  0x668910 = 0xb and 0x4af798 and 0x4af79c increase. When 0x9e2574 is
  not the local team, the local 0x9d49d0 dword is cleared. Then the pick
  is cleared.
- 0x419049 records "UpDateComputerPlayers()." (0x4b7e28). With 0x4aee00
  = 1, 0x90a27c and 0x9d49c0 are saved in 0x9d5ae8 and 0x90a2bc, 0x447d80
  runs and they are restored.

0x4190bc calls 0x4011a0; with 0x7ffe50 set 0x4368a0 follows (not
ported). From 0x4190d0, a positive jam 0x4af678 loses 0x90a26c; at or
below zero it becomes 0 and 0x83a3f2 = 2, otherwise 0x668cce = 0 and
six times rand (0x49c540) gives a target row (& 0x7f), a source row
(& 0x7f) and a shift (& 0x3f), and for k = 0..127 in order 0x85a760[target
× 128 + k] = 0xaa2820[0x85a760[source × 128 + ((k + shift) & 0x7f)]],
in place. The call trace then records "Drawing radar stuff..."
(0x4b7e10). With both 0x71a2d8 and 0x762f54 set the radar overlay at
0x4191d6 runs; 0x4199a7 calls 0x4011a0 again.

### Radar overlay (0x4191d6..0x4199a7)

Verified by the step probe (scenarios 4, 6, 8–14 and 18; see the probe
notes). Ported as `radar_overlay` in `source/core/mission_step.cpp`.
Left and top are 0x66cdc8 and 0x66d194.

1. 0x493090(0, 0, 0x280, 0x1e0); 0x4d858c = 0xe; command 8 (0x4934c0)
   draws 0x85a760 at (left, top), 0x80 × 0x80.
2. 0x41921c, with 0x668cce = 1 and 0x78bd70 ≠ −1: the aim of the
   followed unit (0x6dd208 = 0) or of the first entry of the selection
   list 0x6df160. The target is unit +0x40/+0x42; when +0x40 is −1 it
   is the unit's own position, replaced by the position of unit +0x48
   when that is not −1, then by building +0x46 at ((+0x18 + 1) << 5,
   (+0x1c + 1) << 5) when +0x46 is not −1. **Bug:** in the selection
   path 0x4193d7 tests +0x46 of unit row *loop index* (EDI = 0x67fe56 +
   0x6d0 × i, so row 0 on the only iteration that aims) but reads the
   building from the selected unit's +0x46. The text is "shown" when the
   followed unit's +0x66e > 0, or the first list entry with +0x66e > 0
   (the loop breaks there). Shown on an even 0x6df3b0: GameText row 7
   (0x85f190) at (left + 2, top + 0x76), bank 0x6683e0. The distance uses
   16-bit target and position: max(|dx|, |dy|) + (min >> 2), truncated to
   16 bits, formatted with row 8 (0x85f1e0) at (left + 2, top + 2).
3. 0x4194f9: 0x4d858c = 0xe. With 0x668cce = 0, unit dots for k =
   0..0x6e5b38 with team ≠ 0 and +0xc ≠ 0. Cloaked is +0x688 & 8.
   Uncloaked units are skipped when +0x652 = 1, team ≠ local (0x668ccc),
   +0x654 > 0x78 and 0x9094c0[local] = 0, or when +0x688 & 4, team ≠
   local and 0x9094c0[local] = 0. Colour: 0x75 for team 0x63,
   0x4b0ca0[team − 0x5a] above 0x5a, else 0x4b0ca0[team & 7]. The cell
   is (+0x18 >> 21, +0x1c >> 21), skipped outside 0..127. It shows when
   0x66da10 & 1, always for team 0x63, never when the cell is 5, always
   in radar mode 0x83e4d0 = 2. The position is 0x77b770 (x in the high
   word, y in the low) plus (left, top); while jammed (0x4af678 > 0)
   rand & 0x3f is added to x and then y, each masked with 0x7f (the
   screen coordinate wraps, as in the original). Cloaked dots draw only
   when (0x6df3b0 & 0x7f) ≤ 6, colour 1 if 0x6df3b0 & 2 else 0x9f.
   When (0x6df3b0 & 3) ≠ (k & 1), three more pixels at (x + 1, y),
   (x + 1, y + 1) and (x, y + 1) use the team colour.
4. 0x419753, still with 0x668cce = 0: while 0x9d6300 > 0, each of the
   0x90a26c ticks adds 0x90a9c8, 0x90a9c4, 0x9d6b5c and 0x9d6b58 to the
   box corners 0x909530, 0x909534, 0x994970 and 0x994974 when 0x9d6300 >
   0x1e, then decrements it; below zero it becomes 0. Rectangle 0x493550
   from (0x909530 >> 16 + left, 0x994970 >> 16 + top) to (0x909534 >> 16
   + left, 0x994974 >> 16 + top), colour 8.
5. 0x419830: object slots 0..0x804310. Outside radar mode 2 every slot is
   skipped while 0x6df3b0 & 0xc0. Type 0x1b, live, 0x668cce = 0, cell in
   range, 0x71a2d8 and (0x66da10 & 1 or mode 2): a pixel at the
   (jittered) 0x77b770 position in colour 0x6df3b0 with its low byte
   replaced by (low nibble + 1) (INC AL keeps bits 8..15).
6. 0x41995a: 0x4d858c = 0x1f; 0x493ab0 draws bank 0x7166a8 frame 0 at
   (left − 2, top − 2); 0x41e900 marks (0x7168ce, 0x71693e, 5, 5).

0x4d858c is only ever stored in `legion.exe` (no reads), and 0x419d7f
stores 0xe again later in the step.

### UpDateComputerPlayers (0x447d80)

0x419079: with word 0x4aee00 = 1 the step saves the table cursors
0x90a27c and 0x9d49c0 in 0x9d5ae8 and 0x90a2bc, calls 0x447d80 (608 FPO
bytes, no arguments) and restores both cursors afterwards (0x4190a4), so
the AI's cursor use does not leak into the step. Verified by the step
probe (S3, S19, S20, S22, S26–S31); ported as `update_computer_players`.

1. Return unless word 0x87aa30 is set and word 0x803c40 (human players)
   differs from 0x834f88 (teams).
2. For teams 0x803c40 + 1 .. 0x834f88: when 0x5bbd5c[team] (row +0x1c of
   the 32-byte team rows at 0x5bbd40) is above −1 and 0x6df3b0 & 7 is
   zero, call 0x448390(team, value) at 0x447dd3 (928 FPO bytes).
3. The team in turn is word 0x879cb0, copied to 0x5bcd74. Its call count
   0x8781e0[team] is incremented; while the old value is below 3 the
   routine returns (0x879cb0 does not advance). Otherwise the count
   becomes 0 and 0x468740(team) runs (below; ported as `rate_team`).
4. 0x447e26: when 0x834f88 < 0x5bcd74 or 0x803c40 ≥ 0x5bcd74 (not a
   computer team), 0x447fbd passes the turn: 0x879cb0 + 1, and from 7 it
   becomes 1.
5. A computer team continues at 0x447e50 (`computer_turn`):
   0x87aa32 = 0x834f88 − 0x803c40 (words); the seven 0x5bbd54 dwords
   (row +0x14) get ESI, which is 0 from 0x447e17; every unit 0..0x6e5b38
   (word, inclusive) whose team word is in 1..0x834f88 adds 0x468300(unit)
   to its team's 0x5bbd54. A positive 0x7ffe60[team] counts down, and on
   reaching 0 copies 0x8350d0[team] to 0x6df3c0[team].
   With 0x803c40 ≤ 1 and 0x719fa4 = 0, 0x70d860[team] = −1 sets
   0x70d840 = 0, 0x70d860 = 0x716640 and 0x70db40 = 0x716660 (all
   [team]). Otherwise radar mode 2 (0x83e4d0) returns at once; with
   0x66ccf2 < 0x834f88 and 0x716d70[team] = −1, [0x448e00](#computer-bases-and-team-display)
   runs at 0x447f74, followed by the same reset.
   Then radar mode 2 returns without the turn advance; any other mode
   calls 0x46bec0(team) (below) and advances the turn.
   0x447d80 reuses EBP as a scratch register from 0x447e8b on.

0x46bec0(team) (1088 FPO bytes, 4 argument bytes; ported as
`computer_team_turn` up to its AI callees, verified by the step probe):

1. Word 0x8750d0[team] and word 0x666610[team] count down while nonzero,
   dword 0x5bb500[team] while positive; dword 0x665660[team] counts up.
2. 0x46bf14: for each node of the unit list of team 0x5bcd74 (row +0x10,
   linked at +4) in state 0 or 1 (byte +0x38) with a nonzero +0x18, the
   16.16 quotient +0x18 / +0x24 (when +0x24 ≠ 0) feeds 0x46b820 at
   0x46bf93.
3. 0x46c01b: a second pass over the same list. Nodes not in state 2 or 5
   whose unit (index word +0x10) has word +0x62 = 0 count byte +0x37 up;
   above 1 it becomes 0 and 0x46c300 runs (0x46c098 for state
   3, 0x46c0b2 otherwise). At 0x46c076 the state-3 path compares the
   zero-extended byte +0x4c with −1, which never matches.
4. 0x46c0c5: the jump table 0x46c2d8 on 0x665660[team] & 7: 0 → 0x4697b0
   (0x46c0e8); 1 → dword 0x4b8b28[0x5bcd74] + 1, and when
   (15 − word 0x507484) × 2 / 20 (signed) is not above it, the count
   becomes 0 and 0x469e80 runs (0x46c158), otherwise 0x46bd80 (0x46c162);
   2 → 0x4698f0 (0x46c16c); 3 → 0x46af10 (0x46c176); 4 → 0x46b260
   (0x46c180); 5 → nothing while 0x5bb500[team] > 0, else 0x46ad10(0)
   (0x46c19b); 6 → 0x46b640 (0x46c1a8); 7 → 0x46b6e0 (0x46c1b7).
5. 0x46c294: word 0x875160[team] + 1; when word 0x8753d0[team] is not
   above it, 0x44da70 runs (0x46c2b0).

0x4b8b28 is zero in the image and reset only by 0x448390, so the
original carries it from one mission to the next.

In step 2, the unit's position (record +0x18/+0x1c >> 16) and
((quotient & ~0xff) × 40) >> 16 go to 0x46b820. Then a node not in state
6 whose unit's team is above 0x803c40 gets state 2, +0x3c = 0 and +0x5c =
0, and VehicleOrders(unit, 7, −1, −1, −1, −1) (the table at 0x46c2c0
maps state 2 to order 7). In step 3, state 3 calls 0x46c300(node,
byte +0x4c, +0x50, word +0x5a, +0x58, +0x54, +0x56) and then sets +0x4c
to 0xff; other states call 0x46c300(node, 2, 0, −1, −1, −1, −1).

0x46b820(x, y, value) (224 FPO bytes, `remember_threat`): the 50 rows at
0x666620 (32 bytes: x, y, value at +8, a copy at +0x1c). The first row
with value 0 takes (x, y, value). A row before it within 0xa0 of (x, y)
on both axes gets the value at +8 and +0x1c instead, and the search
ends. Both cases would print through 0x41fff0 when dword 0x4b8b20 is 1;
the image only reads 0x4b8b20 (it is 0), so the port leaves the
messages out. The table was named 0x666628 (its value field) before
this routine was ported; the mission start clears that field.

0x46c300(node, state, value, a, b, x, y) (192 FPO bytes, `order_node`):
nothing for a node in state 6 or a unit whose team is not above 0x803c40.
Otherwise byte +0x38 = state, +0x3c = value, +0x5c = 0, and
VehicleOrders(unit, order, a, b, x, y) with the order from the table at
0x46c3a8: state 0 → 7, 1 and 4 → 2, 2 → 7 when x and y are both −1 and 1
otherwise, 3 and 5 → 1, any other state is itself the order.

### More of the computer turn (verified by S56–S64)

- 0x423f70(unit, order, a, b, x, y) (`queue_order`): like VehicleOrders but
  only for a unit whose +0x82 is −1, with no history lines and no unit-range
  check. With 0x71667c = 1 it queues command 7 (message type 7, handler
  0x445b65, calls it back with 0x71667c = 0). Otherwise +0x64 = 7 for order
  7 or +0x78 = order; with a = b = −1 the masked x/y bounds as in
  VehicleOrders; when x, y ≠ −1 and +0x38 = 0 the cell x × 128 + y (cell
  coordinates, unlike VehicleOrders) must be open ground or FindGoodDest
  runs at 0x4241dd. Then +0x7e = a, +0x80 = b, +0x7a = x,
  +0x7c = y, +0x8e = 0, +0x90 = 1, +0x82 = +0x62 (or +0x64 when that is 6),
  +0x88 = +0x46, +0x8a = +0x48, +0x84 = +0x40, +0x86 = +0x42, the 0x6e75c0
  row is freed, and a computer team's unit whose type has word +0x1c in the
  unit table gets +0x6e = 5 (order 1) or 8 (order 2).
- 0x4697b0(kinds, order) (`list_team_nodes`): the first (word +4) nodes of
  the team's combined list into 0x4c2350 (981 dwords, zero-terminated):
  kind 0 with kinds & 1, kind 1 with kinds & 2, other kinds always; sorted
  by word +0x12 (order 0) or dword +0x18 (order 1), largest first, by
  pairwise swaps. Turn 0 calls it with (3, 0), then 0x469020(node, 0) for
  each entry at 0x46c105 (`assign_attackers`).
- 0x46ad10 (`pick_target`, turn 5 once 0x5bb500 runs out): see the
  comment in the port; it ends in 0x46a690(node) at 0x46aea6
  after 0x5bb500 = (250 − 20 × difficulty) / 20, halved when no enemy team
  has buildings.
- 0x46b640 (`retry_stalled`, turn 6): the first state-2 node with
  +0x1c ≠ 0 and +0x1c (bit 31 dropped) below +0x28 goes to 0x469020(node,
  2) at 0x46b68b.
- 0x46b6e0 (`age_threats`, turn 7) and the rest of turn 7: rows of
  0x666620 that no unit claims (its first live row within 5 cells on both
  axes, row x/y >> 5) lose 1, claimed rows take +0x1c back. Then a unit
  with a target (+0xa0 ≠ −1) gets 0x423f70(unit, 2, −1, target, −1, −1)
  and 0x469020 (0x46c205); a building whose +0x54 is below three quarters
  of +0x58 << 16 with +0x5c = 0, or back above it with +0x5c = 1, reports
  through 0x444c00(8, 0x773410) with words node +0x10 and 1/0 (0x46c285).
- 0x46bd80 (`collect_power_ups`, turns 1 and 6): up to five type 0x1b
  objects; units in state 1, or 2 or 5 with +0x18 ≤ 0, within 7 cells get
  0x423f70(unit, 1, −1, −1, object x >> 16, object y >> 16). The scan zeroes
  the y local when it finds the first object; x starts uninitialized.

- 0x4687e0(node, x, y) (`nearest_units`): the unit nodes of team 0x5bcd74
  into 0x666cc0 (zero-terminated) with their distances (0x429cd0) from the
  node (a building's words +0x18/+0x1c, a unit's cell) or from (x, y) in
  0x5bd440, nearest first by pairwise swaps.
- 0x46af10 (`guard_buildings`, turn 3): ratio = the strongest other team's
  0x5bbd54 over the team's own (16.16; 1.0 when its own is 0). For each
  building node from 0x4697b0(2, 0) whose building type (+4) is 0 or 10:
  0x4687e0(node), defence = node +0x20 plus +0x2c of the team's state-5
  nodes guarding it (+0x3c = node); then while ((threat << 16) / 400 in
  16.16 >> 8) × (ratio >> 8) > defence, candidates from 0x666cc0 (the
  index into it is not reset between buildings) in state 2 add their +0x2c
  and are sent with state 5, +0x3c = node, through VehicleOrders(unit, 1,
  −1, −1, x, y) to the first open cell around the building's centre,
  offsets 0x4b0c00/0x4b0c50[slot], slot < 30.
- 0x46b260 (`answer_threats`, turn 4): clears +0x10/+0x14 of the 0x666620
  rows; the first unit of any team near a row (5 cells) puts its node
  +0x1c/+0x28 there; +0x18 = +0x10 / +0x14 (16.16) or +0x10. Then 50
  rounds: the live row with the largest +0x18 above 0 (nothing more unless
  above 1.0) runs 0x4687e0 at its cell, but the loop then walks 0x4c2350,
  the list 0x4697b0 last made. While +0x14 < +0x10, nodes not near that
  row in state 0 or 2 (computer units) get state 2 and VehicleOrders(unit,
  1, −1, −1, row x, row y), and every walked node adds its +0x2c to +0x10;
  afterwards +0x18 = 0.
- 0x444c00(type, data): the command ring push (`push_command`).
- 0x4698f0 (`build_units`, turn 2): need = the strongest other team's
  0x5bbd54; when that is 0, a value from unit 14's type word (+0x94 of
  the live unit table, a fixed index) and unit-table rows 14 and 19 as in
  0x468300, ((w >> 8) × (ratio >> 8) & 0xfffffc03) >> 2, × 10. The team
  builds when its own 0x5bbd54 is not above (((difficulty + 1) << 16 >>
  2) × (0x834f88 / 2) + 0x38000 >> 8) × (need >> 8) << 0x6665f0[team]
  (low byte). Its buildings are counted by type (23); for i = 0..19 the
  list entry i (+ the main cursor's draw & 3, at most 19), reversed while
  0x666610 runs, of the 20-word tables 0x4c4260/0x4c4288 (0x6df140 = 0)
  or 0x4c4210/0x4c4238 gives a unit type and its building type; the first
  whose building exists, which 0x83a350 allows and the team's cash covers
  (unit table +0xc) is taken. No building of that type may be busy
  (+0x68 = 2); the cost is halved by a running 0x7533e0; then the
  (main cursor % count)-th idle building of the type, if owned by a
  computer team, gets BuildingOrders(building, 2, unit table +0x10 / (1, or
  2 with two or more such buildings), unit type, 1) and 0x6665f0 counts
  down.
- 0x469e80 (`weigh_options`, turn 1 at its limit): the strongest other
  team's 0x5bbd54, times (x >> 8) × 204 once per team beyond two, over the
  team's own (16.16) must exceed 2.0 (or the own sum is 0) to weigh three
  unit options: with type 5, 9 or 13 units counted in 0x834a80, values
  from unit records 14, 2 and 33 (+0x94, a fixed index again) and unit-table
  rows 14, 2, 33 against row 19, ((ratio >> 8) × (w >> 8) >> 10) × ((cash /
  dword 0x4c0c8c) << 16 >> 8); the cash quotient is set only with type 5
  units. When the largest option is 0, each building type gets a weight in
  0x666c60: 0x4c4440[type] << 16, × 12 / 256 per building of the type
  owned, & 0xffff0000, zeroed when 1.5 × its price exceeds the cash with
  one owned; then type 2 gets 0x27100000 unless power use (0x763380) is
  below production (0x6683d0), types 5, 9 and 13 keep theirs, all others 0.
- 0x46a5b0 (`pick_building`): the heaviest type of 0x666c60 that
  0x4addc0[tech + 10 × type] allows (tech 0xa23500, or 3) goes to
  0x448390(0x5bcd74, type); disallowed types are zeroed and it looks again.
- 0x448390(team, type) (`place_building`, also every eighth frame from
  0x447d80 for teams with row +0x1c ≥ 0): row +0x1c = type, 0x878200 = type;
  if the team 0x5bcd74 cannot pay (building table +0xc, halved by a running
  0x7533e0) its 0x8030f0 and 0x6e5c30 become −1. Otherwise, with no site
  (0x8030f0 = −1) 0x448730 looks for one (call at 0x4484d2); with one,
  nothing while 0x70db50 is set, 0x8030f0 = −1 while 0x6e5c30 is set, else
  0x859720 = 0 and 0x421d40 places it at 0x4485e6.
  0x448730's result goes to 0x6e5c30; 9 (no site within 10 rings) makes
  0x448390 restart the search from another of the team's buildings: from
  0x70d840 + k (k = 0x83a402 down to 0, wrapping at 0x83a402) the first
  building of the team that is not of type 6 or 3 and differs from the
  current (0x70d860, 0x70db40) in both +0x18 and +0x1c becomes 0x70d840,
  0x70d860 and 0x70db40, with 0x859720 = 0.
- 0x448390's placement (0x4485c4): 0x859720 = 0, then 0x421d40(type, team,
  site x + 1, site y + 1); 0x7f7df0 = −10 − building table +0x10 (÷ 4,
  toward zero, while 0x7533e0 runs), 0x8030f0 = −1. A refusal (−1) sets
  0x7f7df0 = 0x7fbe30 and moves to the first building k = 0.. of the team
  from 0x70d840 + k (wrapping at 0x83a402) that differs from the current
  (0x70d860, 0x70db40) in both +0x18 and +0x1c; success clears 0x4b8b28
  and row +0x1c (−1).
- 0x421d40(type, team, x, y) outside the startup (`order_building`): −1
  for type > 22, x or y < 1, x + w + 1 or y + h + 1 ≥ 128 (w/h from the
  0x6df140 variant, h + 1 for tile 6 below a human team's footprint, w + 2
  in radar mode 1), a team whose HQ 0x716d70 is not its own (types other
  than 0), a price above the cash (halved by 0x7533e0; the local team
  hears sample 49 via 0x46f640), or the building limit (800 / 0x834f88; the
  local team gets the 0x4b811c message). Types 6 and 14 must lie within
  half the team area + 20 (computer) or + 10 of its centre by the corner;
  other types but 0, 1 and 3 within + 11 or + 5 by the footprint's centre,
  with every footprint tile on open ground. Every footprint tile then
  needs no unit mark, ground class 1 or 2, and terrain (0x773450) other
  than 6..8, 0xe46..0x102e, 0x491, 0x492, 0x49b, 0x49c; type 1 needs open
  ground at (x, y). After the limit again, a slot (0x420180, unless
  0x6e5a60) goes to 0x4b5654. With 0x71667c = 1 the local or a computer
  team reserves a second slot and queues command 1 (type, team, x, y,
  slot); with 0x71667c = 0 (message type 1 in ExecMessageQueue, which first
  sets 0x4b5654 to the queued slot) the placement continues at 0x4224e3
  like the startup (`place_tail`, `finish_building`). The record's +0x6c
  and +0x70 take the build time (building table +0x10, quartered by a
  running 0x7533e0 or 0x9d5a70); only during the startup (0x4adb30) is
  +0x6c set to 1. A refused local team hears sample 0x859654 (0x46f640).
  Message type 5 (0x445af4) calls BuildingOrders with the queued words.
- 0x468920(node, range) (`enemies_near`): from the node's cell (a unit's
  cell, a building's words +0x18/+0x1c plus half its size; other kinds use
  an uninitialized local), the unit nodes of teams 1..0x834f88 other than
  0x5bcd74 within the range or whose weapon range +0x92 exceeds 32 × the
  distance go to 0x665690 (count 0x5bb520, byte distances 0x5bcd80, taken
  flags 0x667f00 cleared), nearest first.
- 0x469020(node, mode) (`assign_attackers`, turns 0, 6 and 7): range
  0x4c4208[mode] (5, 7, 10); nothing for a unit node in state 4 or when the
  node's enemy sum +0x14 + 4 × mode is not positive; 0x4c4204 = 0. After
  0x4687e0(node) and 0x468920(node, range), the target is the free enemy
  nearest the first listed unit, measured with the low words of the raw
  16.16 positions. For each listed unit node (not state 6, and not held in
  state 4 by a node with a higher +0x12): its strength +0x2c is scaled by
  (0xb6 − d²) / 0xb6 when positive, d measured from the node's position
  (raw low words again) to the target's x cell used for both coordinates;
  when 3/4 of its own strength is below that, it joins (0x5bbe20/0x5bb530,
  and the taken flag at the attacker count, not the enemy's index). Once
  the joined strength exceeds the target's (or that is 0), each joined
  node not already set on this target gets state 4, +0x3c = node, +0x5c = 0
  and VehicleOrders(unit, 2, −1, target unit, −1, −1) (computer teams
  only), all get +0x40 = target unit, and the next free enemy nearest the
  current unit becomes the target. Remaining joiners are dispatched at the
  end. Two quotients at 0x46902f and 0x4691a7 are computed and unused.
- 0x46a690(node) (`attack_target`, from 0x46ad10): the need is a unit's
  +0x28 + +0x2c, or a building's ((w >> 8) × (ratio >> 8) >> 10) × ((+0x12 /
  50) << 16 >> 8) + +0x28 (the unit-14 strength of 0x468300 again), raised to
  ((w >> 8) × (ratio >> 8) & 0xffffff01) >> 1; other kinds use an
  uninitialized local. After 0x4687e0(node), the team's unit nodes in
  state 1 on this target count their +0x2c (flag 0x667f00[unit index] = 1,
  others 0); then listed units in state 2 with +0x18 ≤ 0, or state 1 on
  the target, join until the sum reaches the need. Too little with a
  nonzero +0x28 returns 0, and 0x46ad10 then adds 2 to 0x6665f0 (at most
  3) and grants one more round. Otherwise each joiner not already on the
  target (computer teams only) gets state 1, +0x3c = node, +0x5c = 0 and
  VehicleOrders(unit, 2, building or −1, unit or −1, −1, −1), and the
  result is −1.
- 0x44da70 (`play_cards`, the turn's tail when 0x875160 reaches 0x8753d0):
  the computer team's card play, verified by S74 and the turn scenarios.
  Nothing while 0x92ab00[team] > 0. 0x4697b0(3, 1) lists the combined list
  by +0x18. For each node until a card is found (0x8753c8 = the best node
  so far at the top of each pass): the hand 0x75ba20[team × 8 + 0..4] runs
  the handler table 0x4b9080 (card 11: 0x44d2b0 clears +8 of the 50
  twelve-byte rows at 0x875170 and returns −1; card 23: 0x44d300; entries
  from 53 on are text, so the port throws; others are null). Without a
  card, 0x44d960 picks one: one main-cursor draw (& 0xf) unused, then the
  hand's cards with flags 2 and 8 (0x4c20d0; card −1 reads the 12 bytes
  before the table) whose 0x44d680 target node has +0x14 ≠ 0, the larger
  +6 − +7 winning. Then, for a building node or one in a higher state than
  the last, 0x44d440(team, +0x1c / +0x28) may pick a card from the hand by
  value (0x44d510 over three modes in a random order, the main cursor % 3);
  building nodes need flag 8, untargeted cards skip units with +0x688 &
  0x40000, and in a single-player campaign a targeted card is dropped when
  the node's +0x8 enemy is a human unit. The chosen card (0x8750c0, count
  0x8750e0 = 1) is played on the node, or its +0x8 for flag 8 (none with
  flag 2 while 0x8750d0 runs): command 0xb with word 0 = (card + 0x384) |
  hand slot << 12 and word 2 = team << 12 | target index & 0xfff, then
  0x875160 = −10; flag 0x20 also runs 0x469020(node, 2) (0x46b610).
- 0x44d680(flags) (`card_target`): an enemy building node by the HQ chain
  (0x100: types 5, 9, 13 in that order), the lowest +0x20 − +0x14 with
  +0x20 / +0x14 below one half (0x80), the smallest (0x200) or largest
  (0x400) +0x20.
- 0x44d510(team, &value, mode): the hand's card with the smallest flag
  byte (+4 unsigned, +6 or +7 signed by mode) above half the value, else
  the largest; the value becomes value × (last byte seen / 100).
- 0x44d300 (card 23): outside a single-player campaign, for a team with
  0x716640/0x716660 set, cash ≥ (16 + 4 × headquarters) × 125 and the
  strongest other team (0x4677a0) at least 10 times its 0x5bbd54: card 23.
- 0x448730(team, x, y, w, h) (`find_site`): per-team state at 0x4e08a8
  ..0x4e0ad0 (phase, ring, the current step, the bounds of the ring, the
  candidate, the best fallback). A new search (0x859720 = 0) starts one
  ring out at (x − w, y − h). Each call takes up to 13 steps along x then
  y; a step inside the starting area is skipped, but 0x448899 compares the
  x step with the area's y bound 0x4e08f8. Leaving a ring widens it (ring
  × w and h, +4/+3) and returns 9 beyond ring 10; leaving it in phase 1
  ends the call with phase 2 (the best fallback is used next call) and
  result 1. The candidate is clamped to the map, but the y clamp writes x
  (0x4489de). A footprint is free when every cell is open ground
  (0x8352f0 = 1, or 2 owned by the team in 0x8464f0) without a unit mark
  (0x6d3920). A free site within 11 cells (20 for building types 6 and 10)
  of the centre of the team's area (0x773440..0x77b480) is taken: 0x8030f0
  and 0x803100 get it, the search ends (0x859720 = 0), 0x8031a0 marks the
  8 x 8 cells of the footprint that are not class 2, and 0x803c10/0x803c20
  record it. A free site farther away becomes the fallback (phase 1) when
  nearer to (x, y) than the last; a blocked one resets 0x8030f0 and
  0x7f7df0. The 0x4e08a8.. arrays are touched only here and in 0x448e00,
  so they outlive a mission in the original.
  At B11 frame 3,777 the 6 × 4 team 2 candidate (49,125) becomes
  (122,125). The last cell is 0x4000. 0x448a61 then reads the first
  of six HUD words at 0x8392f0, normally 15. 0x448a85 would read
  the first macro height at 0x6d7920. When the terrain byte is
  2 the ownership test reaches 0x84a4f0, the 16-byte gap before
  the overlay. Its zero initial state is inferred. 0x448d5e reads
  the same terrain to prepare a footprint. See [the B11 comparison](qemu-probe.md#ai-sites-at-the-map-edge).
- 0x423250 BuildingOrders(building, order, time, type, flag): nothing for a
  building with no team (+0) or +8 = 0; time = max(time, 0x803c48 + 10).
  With 0x71667c = 1 the time is quartered by a running 0x7533e0 or
  0x9d5a70 of the owner and the order becomes command 5 (words building,
  order, time, type, flag) for the local team or a computer team. Without
  it, order 0x3e7 sets building +0xac = type and +0xb0 = flag; other
  orders continue at 0x4233fa: +0xac = +0xb0 = −1, +0x68 = order, and
  for order 2 +0x6c = +0x70 = time, +0xa4 = type, +0xa8 = flag. A
  production log follows only when 0x4af630 is 1, which the image never
  sets.

### 0x424c20's path at 0x424d2b (team 0x2707, type 0xa6, team 0x63)

Ported as `create_unit_in_step` for calls during the step (the power-up
drop). With 0x6e5a60 = 0 a unit row is reserved: from (team − 1) × (180 /
0x834f88) for 180 / 0x834f88 − 1 rows, or rows 0..0xb0 with one player or
for team 0x2707; the first row with team word 0 and +8 = 0 gets +8 =
0x803c48 + 10 (0x6e5b38 = 0xb2) and goes to 0x4b5650; none returns 1. With
0x71667c = 1 the local team, a computer team or type 0xa6 reserves a second
row and queues command 2: words type, team, x, y, dword cost, the team's
cash for teams 1..6, words 0x4b5bb0, 0x4b5bb4, 0x4b5bb8 and the row.
Otherwise direct creation continues at 0x424fd2. Static inference for
type 166 gives a self-destruct report through row 283 and the four-line
ring. With 0x834f88 = 0 the original divides by zero at 0x424d46.
`ObjectWorld::create_unit` now handles both immediate and queued calls,
including team 99 bypassing the unit cap.

### Message type 2 (0x445a2a) and the power-up draw (0x42f150)

Type 2 stores word +0x16 in 0x4b5650. Team 0x2707 creates object 27 with
0x429de0(0x1b, 1, x, y, −1, kind); kind 0x29a sets 0x9d5a20[team] = 1;
any other type restores the sender's cash (teams 1..6) and 0x4b5bb0..
0x4b5bb8, calls 0x424c20 (with 0x71667c = 0 it reserves a row and
creates the unit at once through 0x42509c, the body `create_unit`
already ports), then resets them to −1, −1 and 0.
Object slots start at 0x71b600 (stride 0x410). The draw callback 0x42f150
tests the screen position against −32 and (0x80315c + 1) × 32 /
(0x7166a4 + 1) × 32, picks the bank from +0x90 & 3 (1: 0x78fdd0, 2:
0x79fde0, else 0x71b320), and queues frame 3 as command 4 (0x493790) and
the +0x30 frame (0x493970) at (x − 22, y − 16). Verified by S77, which
also creates an off-screen team 2 unit (cost 100, cash 4321).

### Unit sprites (0x426600, 0x4271a0) and DrawSortedDrawList's unit pass

0x426600(unit, bank, frame, x, y) draws one frame of a unit. Cloaked units
(+0x688 & 4 without & 8) draw only bank 0x70e360 frame 0 at (x − (0x40 −
+0x662)/2, y + +0x664 − 0x60) and a 4 × 7 redraw, once per unit. Otherwise
+0x660 drops by the lift (+0x38 >> 13) + 1. The first call for a unit
(0x4af900 holds the last one) draws a marker (0x493790): by type from the
table at 0x426e8c/0x426ec8 (banks 0x804064, 0x8046e0 at fixed offsets
from the map position; 0x66d900 types use the call's own bank and frame
at (x + 2, y + 2); types 20 and 42 with side 0 draw none). A second call
with +0x67c shots left moves x and y by the 0x4b9e88/0x4ba288 entry of
+0x50 (recoil). The frame is then drawn by +0x652/+0x654 (fade) and the
+0x688 flags 0x40, 0x4000, 0x8000 with 0x493970/0x493790, or shaded
(0x493240, command 100, level at +0xe; level (100 − clamp(fade − 20,
0, 100)) / 7, at least 6 for the local team, 6 when fully faded and
shown through 0x9094c0); flags 0x401 while +0x2c/+0x30 move add two
trailing copies. In mode 2 (0x83e4d0) the owner's name is written above
(0x4945a0 with 0x6683e0) when 0 < x < 600.
0x4271a0 draws a tank: side 1 hull 0x762f58 (size 0x48 × 0x31) and turret
0x66cdb4 offset by tox/toy row 7 (0x9e51c0/0x9e3dc0); side 0 hull
0x75ed44 (type 2's size words) and turret 0x66cda8 offset by the type's
row; facings ((+0x34 or +0x50) >> 17 + 11) & 31.
After the callback, team 1..6 units with +0x65c draw the power level
(+0xae + 8), the 0x11 marker and status icons 6/8/7/0xd/0xe/0x10 from
0x83a340, hidden for faded or cloaked enemies, then redraw the cells.
The corner pass (0x431993) draws frames 0..3 of 0x834f8c for the selected
unit or group (then 0x430e90) and while +0x66c blinks (bit 3
clear), counting it down by 0x6df0f8. Verified by S78 and S79.

### VehicleOrders (0x423710)

Frame-based, (unit, order, a, b, x, y), all used as words; ported as
`order_vehicle` (`vehicle_orders` inside the step), verified by the step
probe through direct calls (S48–S51) and the AI path (S52, S53). It
copies "In VehicleOrders", "... - queue", "... - fake/666/bliz",
"... - mus/stop", "... - mobile", "FindGoodDest" and "After FindGoodDest"
(0x4b81f4 down to 0x4b8158) into the history ring 0x4f7358 as it goes.

1. Returns for unit −1 or above 0x6e5b38, a unit whose team is 0 or 0x63,
   whose +0xc is 0, or whose type +2 is 0. Order 2 also needs word +0x16
   of the unit-table row of the type (0x4c086e) and a target b other than
   the unit itself. Below order 0x29a a target b (not −1, at most
   0x6e5b38) must be alive the same way. An order equal to the current
   one (+0x78 order, +0x7a x, +0x7c y, +0x7e a, +0x80 b) returns.
2. With 0x71667c = 1, for the local team (0x668ccc) or a computer team
   (team above 0x803c40 with 0x4aee00 = 1), the order becomes command 6
   (words order, a, b, x, y, unit at 0x773410, 0x9e2d80 = 0x26) in the
   ring 0x671a20 unless it is full; then it returns.
3. Order 0x15: +0x26 = a, +0x62 = +0x64 = 0. Order 0x29a: +0x18/+0x1c =
   x/y << 16, +0x62 = b unless b is −1, +0x64 = 0, and +0x2c/+0x30 = 0
   when +0x62 is 0. Order 0x29b: for 1 ≤ a ≤ 0x834f88, team a's cash
   0x834a00[a] = x << 16 | y (words).
4. Otherwise +0xd0 = +0xd4 = 0 and the 0x6e75c0 row in +0xd6 is freed
   (+0xd6 = −1, word 0 of row = −1). With +0x689 & 0x80 it ends with
   +0x62 = +0x64 = 0. For the 0x75ba10 team, order 2 with a ≠ −1 sets
   0x8464ec to 1 if it was 0 and 0x7733f8 to 0. Order 7 sets +0x64 = 7,
   any other +0x78 = order. Order 7 for type 0x2a with +0x2c, +0x30 and
   +0x62 all 0 sets +0x62 = +0x64 = 0x14 and returns.
5. With a = b = −1, x or y outside 0..0xfff (after & ~0x1f) returns.
   With x, y > 0, +0x38 = 0 and order ≠ 7, the cell (x & ~0x1f) × 4 +
   (y >> 5) must be open ground (0x8352f0 = 1, 0x6d3920 = 0), or
   FindGoodDest 0x424460(unit, x, y) picks the destination ("After
   FindGoodDest" in the ring; x and y become its cell << 5). FindGoodDest
   steps from (x >> 5, y >> 5) away from the unit: the sign pair of the
   unit's cell minus that cell indexes the nine words at 0x4b5ed0 (−1 for
   none), whose direction picks the step signs from 0x4b9e48 (x) and
   0x4b9e68 (y); the first open cell without a unit mark is the result,
   the 30th step is taken unchecked, and leaving the map returns the start
   ((y << 16) | x, x sign-extended). 0x423f70 calls it with cell
   coordinates, which it shifts again.
6. With +0x688 & 0x20000, x, y ≠ −1 and order 1: when the cell
   (x >> 5, y >> 5) is inside the map and open ground, marks equal to
   unit + 1 in 0x6d3920 within 3 cells are cleared and the unit moves to
   the cell corner (x/y >> 5 << 5, << 16); then +0x62 = 0, the flag is
   cleared, +0x78 = 7, and it returns.
7. +0x648 = 0; order 2 sets +0x64c = 0, order 1 for a computer team's
   unit +0x64c = 1; +0x7e = a, +0x80 = b, +0x7a = x, +0x7c = y, +0x8e = 0,
   +0x90 = 1, and the 0x6e75c0 row is freed again.

0x468740 (160 bytes) walks the team's unit list (row +0x10, nodes linked
at +4, unit index at node +0x10), storing 0x468300(unit) at node +0x2c.
It then walks the combined list (row +0x8, linked at +0), calling
0x468600(team, x, y, node) with the node's cell. Node +0x36 = 0 means a
unit (+0x18/+0x1c >> 21 of the record at node +0xc), and 1 a building
(+0x18 + +0x20 / 2, +0x1c + +0x24 / 2, each halved with signed rounding
toward zero). Any other kind keeps EBX/EBP from the previous node; for
a first node they come from 0x468740's uninitialized local (the port
throws "Unported uninitialized position at 0x46877d" there).

0x468600(team, x, y, node) (320 FPO bytes, 16 argument bytes; ported as
`rate_position`, verified by the step probe) rates the threat around one
node of the team's combined list:

1. Clear node +0x8, +0x14, +0x18, +0x1c, +0x20, +0x24 and +0x28.
2. For every team t = 1..0x834f88 and every node of t's unit list (row
   +0x10, linked at +4): skip the unit (the record at node +0xc) unless
   its word +0 is in 1..0x834f88 and +0x688 & 0x10000 is clear.
   d = 0x429cd0(x, y, unit +0x18 >> 21, unit +0x1c >> 21), taken as a
   16-bit signed value.
3. Band b: 3 when unit word +0x92 > d × 32 (in range), else 1 when
   d < 5, 2 when d < 7, 3 when d < 10, none otherwise.
4. With a band, the unit node's +0x2c (the value 0x468740 stored from
   0x468300) is added to the first b dwords of a three-dword sum, last
   first (`movl %ebp, 0x4(%eax)` after `subl $4` writes back to the
   slot it read). Enemies (t ≠ team) add to node +0x14, +0x18 and +0x1c,
   and set node +0x8 to the unit node; the team's own units add to
   node +0x20, +0x24 and +0x28. So the first dword (+0x14 or +0x20)
   sums every rated unit, the second bands 2 and 3, and the third
   only band 3 (within weapon range +0x92 or 7..9 cells).

0x429cd0 (not in the FPO table; it has a frame) is the distance in
cells already ported as `distance`: max(|dx|, |dy|) + min(|dx|, |dy|)
>> 2 on 16-bit arguments.

0x468300(unit) (768 FPO bytes, 4 argument bytes; ported as
`combat_value`, verified by the step probe) takes a 16-bit unit index; its offsets
below are from the unit record at 0x67fe10 + 0x6d0 × index (word +0
is the team, used for 0x9d5a70[team]). It returns the unit's combat value in the
16.16 fixed-point style of the CRT-free division idiom (`shrd 16`,
`sar 16`, `idiv`, `shld 16`):

1. h = ((+0x10 + 1) << 16) / ((word +0x14 << 16) + 1) when dword +0x10
   (hit points, 16.16) is nonzero, else 0.
2. w = (word 0x4c0e16 << 16) / (word +0x96 << 16) in 16.16 when word
   +0x96 is nonzero, else 1, so v below is 0. A zero w becomes 0x10000;
   with 0x4c0e16 = 60 (unit table row 19 +0x1a) a quotient of 0 cannot
   occur.
3. Two 14-way jump tables (index bytes at 0x468564 and 0x4685cc, targets
   at 0x468528 and 0x468590; inputs word +0x94 − 2 and word 0x4c0e12 −
   2, each 0..0x29, anything else → class 0) map unit types to classes
   0..13. Each class selects the dword at 0x4b5ef0 + 80 × class; the
   ratio a = attacker / defender is computed in 16.16. 0x4c0e12 (row 19
   +0x16) is 18, class 0. A divisor of 0 or a quotient beyond 32 bits
   would raise #DE; the port throws "Divide error at ...".
4. v = (((w >> 8) × (a >> 8)) >> 8) × (h >> 8). Unless +0x688 & 0x400,
   v is multiplied by 16 when 0x9d5a70[team] > 0; with 0x400 set it is
   always multiplied by 16. The result is v >> 2 (arithmetic).

Both index tables (decoded from `legion.exe`; the disassembler shows
them as instructions from 0x468527 on) give the same mapping from the
type word to the class: 2 → 1, 15 → 2, 18 → 0, 20 → 3, 31 → 4, 33 → 5,
34 → 6, 35 → 7, 38..43 → 8..13, and anything else → 0. Note that the
first case sets 1, not 0: the case order is 1, 2, 0, 3, 4, ...

### Power-up drop (0x41a7d0..0x41a9a3)

Runs when word 0x803c40 ≥ 1 and word 0x4aee00 = 1. Verified by the step
probe up to the 0x424c20 call (S3, S21–S25); ported as `power_up_drop`.

1. In radar mode 2 (0x83e4d0) the countdown 0x4af8f8 is clamped to 0x32.
   It then loses word 0x6df0f8 (signed); while it stays above zero
   nothing else happens.
2. 0x4af8f8 = 0xfa, then (rand & 0x1f) + 0xfa. x = rand % 29 × 4 + 4,
   then y the same (signed IDIV, clamped to at least 4).
3. The cell is rejected unless 0x8352f0 is 1 or 2 and 0x6d3920 is zero.
4. While 0x4af8fc < 6, any live type 0x1b object in slots 0..0x804310
   within 10 cells in both x and y rejects the cell.
5. With 0x4af8fc ≥ 5 nothing is dropped. Otherwise pick = rand & 0x3f is
   kept at EBP−4 and the type is the word 0x4af878[pick] (a 64-entry
   table in `.data`, never written). In radar mode 2, types 0xe and 2
   become 0x16 and 0x15, then type 0xc becomes 0x16. At tech level 0
   (0xa23500), types 0, 6, 7, 8 and 0x10 become 0x15. Terrain 3
   (0x70db34) makes every type 0x14.
6. 0x424c20(type, 0x2707, x × 32 + 12, y × 32 + 12, 0), then
   0x4af8fc + 1. Team 0x2707 (9991) uses 0x424d2b.
   S21–25 set the team count before the division at 0x424d46, so the
   [step comparison](qemu-probe.md#updatecomputerplayers-and-the-power-up-drop)
   includes the reservation, command 2 and count. At 0x445a2a this
   team creates object 27 through 0x429de0. Direct admission of an
   ordinary unit for this team has no known campaign caller.

With 0x66d3a0 = 1, 0x4199ba draws the pause menu: rectangle command
(0xd0, 0xc0)–(0x1a8, 0x118) colour −1, then GameText rows 9–12 with bank
0x66cdb8 at x = 0x13c − width/2 (signed halving) and y = 0x1450 + 20i,
which 0x4945a0 reads as the large font at 200 + 20i. 0x6df3d4 = 1. A
press (0x7167de = 1) with x in [0xdc, 0x1b4] picks row (y − 0xdc) / 20,
truncated toward zero, so y = 201..239 all give row 0: row 0 resumes
(0x66d3a0 = 0), row 1 sets 0x9e2d84 = −1, row 2 sets the local 0x9d6310
and, with 0x803c40 > 1, writes a unit dump with fopen 0x49c410 and
fprintf 0x49c3a0 (not ported). 0x419bc0 calls 0x4011a0.

0x4941f0 returns the large-font width: it measures the first byte
before testing for the terminator, looks the glyph up at 0x4d81f8 with
the byte sign-extended (0x4945a0 zero-extends it), adds 8 for a space,
nothing for glyph −1 and otherwise the word at 0x4d83f8 + 2 × glyph.

### DrawMessage (0x41fb20)

Called after "DrawMessage()." at 0x419bc5; verified (`draw_message`).
The speed is the word 0x6df0f8, with 1 counted as 2. The fade dword
0x4b5b40 is clamped to 0..15. Nothing more happens unless the word
0x773408 is set. A message 0x6df1b0 shorter than 2 or longer than 0x1ff
bytes clears 0x773408. Otherwise sprintf "%s  " (0x4b8114) writes it to
0x4ddb68. While the typed count 0x79fde4 (signed word) is below the
length, below 9999 and below 0x1fe, it advances by the speed, the line
is cut at the old count with "-" and 0x4b5b44 = 1 − 0x4b5b44. 0x494990
(a bare RET) is called, then 0x4945a0 draws the line with bank 0x6683e0
at x = (fade << 10) + 4, so colour 15 − fade, and y = 0x196. 0x41e900
marks (0x7168ce, 0x71693e + 12, 10, 1). The fade then loses the raw
0x6df0f8 and stops at 0. With the word timer 0x805a54 non-negative and
the message fully typed, the timer loses the speed; at zero or below
0x773408 and 0x79fde4 are cleared.

### DrawMajorMessage (0x41fd80)

Called after "DrawMajorMessage()."; verified (`draw_major_message`).
Nothing happens unless the word 0x83a3f0 is set.
- With n = word 0x8350e0 and width w = 16 + 8n, the base
  b = 0x85e768 + 32 × 0x7166a4. 0x493090 sets the queue bottom to
  b − 1. 0x41e900 marks x = 0x7168ce + (L >> 5) with
  L = (32 × 0x80315c − w) / 2 + 0x85e76a, y = 0x7166a4 + 0x71693e − 1,
  (w >> 5) + 2 wide and 2 high.
- The rising count r = word 0x834f80 and falling count f = word
  0x859526 choose the drawing. If r ≤ 12, a box of height r is drawn.
  Otherwise, if f ≤ 12, f is clamped at 0, stored, and a box of height f
  is drawn.
- Otherwise a 12-high box and the text 0x66d1a0 are drawn at
  (L + (w − 8n)/2, b − 11) with bank 0x6683e0.
  - When 2n + 12 ≥ f, s = ((f − 12) >> 1) + 1 characters show.
  - Otherwise s = ((r − 13) >> 1) + 1 characters show, and while
    0 ≤ s < n, sample 0x8595f8 plays (0x46f640 with 0x71a038 and 0x40)
    on alternate calls, toggled by 0x4b5b48.
  - With 0 ≤ s < n the text is cut at s with "-" for the call and the
    two bytes are restored afterwards.
- Boxes come from 0x493670, which is 0x4935e0 with the colour negated.
  Here the colour is 1, so −1 is stored.
- Then r gains the raw 0x6df0f8 and f loses it. A negative f clears
  0x83a3f0.

### DrawConsoleMessages and Update Credits (0x419c7d..0x41a097)

Verified (`draw_console_messages`, `update_credits` and the code between
them in `local_player_pass`).

- Console (0x419c7d): if read 0x9d5a44 equals write 0x92ab58, the age
  0x4b5b4c is set to 0. Otherwise rows run from the read index while
  `(row & 3) != (0x92ab58 & 3)`, compared as low bytes, printed with
  0x4945a0 from 0x90a5c0 + 256 × row in bank 0x6683e0, starting at y = 2.
  - x is 0x88, but the read row fades out with x = (age << 10) − 0x74378
    once age ≥ 0x1d1. At 0x1d1 that gives 0x88 again.
  - y grows by 9, plus 3 when 0x5474a4 == 1. 0x5474a4 is set by options
    toggle 0xc at 0x40e104 (`MissionSettings::field_5474a4`).
  - Then 0x41e900(camera x + 4, camera y, 10, 2). The age gains 0x90a26c,
    and above 0x1e0 it loses 0x1e0 and the read index advances (& 3).
- 0x419d67: 0x493090 with 0x85e774, then 0x4d858c = 0xe.
- Radar view (0x419da8), when 0x71a2d8 is set and 0x668cce != 1: take
  a = 0x77b770[camx × 128 + camy] and
  b = 0x77b770[(0x80315c + camx) × 128 + 0x7166a4 + camy − 129]. If
  int16(a >> 16) ≥ 0, int16(a) ≥ 0, int16(b >> 16) ≤ 0x80 and
  int16(b) ≤ 0x80, draw rectangle 0x493550(0x66cdc8 + hi(a),
  0x66d194 + lo(a), 0x66cdc8 + hi(b), 0x66d194 + lo(b), 1).
- Record "Update Credits" (0x4b7d6c). Clamp the eight credits 0x834a00
  to 0..999999.
- Displayed credits 0x6ccad8 move toward 0x834a00[0x668ccc] when
  0x803c40 ≥ 1:
  - Upward by `((target − shown) & 0xfffffc0f) >> 4` (signed shift)
    + 50, capped at the target.
  - Downward the same way.
  - Each move sets 0x803160 = 3 and adds a word tick to 0x9de400: the
    signed difference >> 4, with AL masked by 0xc0, + 0x32 (word add).
    Above 100 the tick resets.
    - Rising plays sample 0x8595b0 at 0x719ff0 volume 0x28 (0x46f640).
    - Falling uses 0x46f720 with 0x2af8 and 0.
- 0x4d858c = 0x1e and 0x803160 = 1. 0x494990 (a RET stub) is called.
  "%d" (0x4b7d68) of 0x6ccad8 is drawn digit by digit with 0x4932f0 from
  bank 0x66d904, frame = byte − '0' (a minus sign gives 253), at x = 4
  + 16i, y = 0x1a4. Then 0x803160 decrements, 0x4d858c = 0xe and
  "Draw Power" (0x4b7d5c) is recorded.

### Draw Power, Draw Pointer and the HUD timers (0x41a097..0x41a9a3)

Verified (`draw_power`, `draw_timers`).

- Power (0x41a097): the shown use 0x90a274 and supply 0x92ab54 each move
  by one toward 0x6683d0[p] and 0x763380[p] (signed words). If the use is
  then 0 and the supply positive, the supply becomes −1.
  - When supply > use and 0x6df3b0 & 4, frame 0 is drawn.
  - Otherwise the frame is supply × 21 / use (0 when the use is 0),
    capped at 21.
  - Drawn with 0x4932f0 from bank 0x7f7e20 at (0x73, (0x7166a4 << 5) + 3).
- "Draw Pointer" (0x4b7d4c), 0x493090 with 0x85e774, 0x4d858c = 0xe.
  - With a pick 0x7fbe44, v = 0x75ba20[pick + 8 × 0x9e2574] (signed),
    minus one when ≥ 0x19, is drawn with 0x4939c0 from bank 0x6ccad0 at
    the pointer minus (15, 16).
- 0x41a225: by 0x77b762 the pointer bank 0x4c4e70, frame 0x4c4e74 and
  hot spot 0x4b95fc/0x4b9600 (`LoadingDisplay::adjustment`) are set:

  | 0x77b762 | bank | frame | hot spot |
  |---|---|---|---|
  | 0 | 0x83a4c0 | 0 | 0, 0 |
  | 1 | 0x77b450 | 0 | −7, −7 |
  | 2 | 0x7ffed4 | 0x9d5ae0 | −24, −22 |
  | 3 | 0x8532d0 | 0x9d5ae0 | −38, −22 |
  | 4 | 0x671a10 | 0x9d5ae0 | −20, −24 |
  | 5 | 0x66cdc4 | 0x9d5ae0 | −20, −24 |
  | 9 | 0x716670 | 0x9d5ae0 & 7, 7 → 0 | −24, −22 |

  Other values change nothing. Then 0x9d5ae0 = (0x9d5ae0 + 1) & 0xf,
  0x493090 again, and "After Draw Pointer" (0x4b7d38).
- While 0x9094ac != −1: 0x4d858c = 0x1e and 0x90a9c0 += speed. Above 4
  it loses 4 and 0x9094ac advances, becoming −1 at 0x4b. Then
  0x41e900(camera x + 4, camera y, 3, 3).
- For each team i: a positive 0x9d5a70[i] loses the speed, clamped at 0.
  A positive 0x7533e0[i] loses the speed. For the local team, GameText
  row 13 (0x85f370) is formatted into 0x4dc128 and drawn with 0x4945a0
  (bank 0x6683e0, x 0x23f, y (0x7166a4 << 5) + 0x85e768 − 0xe), then
  0x41e900(camera x + 0x11, camera y + 0xc, 4, 2). A negative value
  becomes 0.
- 0x41a543: a positive time-out counter 0x90a210[p] shows
  r = (0x6270 − v) / 60 as "%d.%02d" (0x4b7d30) of r / 60 and r % 60,
  drawn with 0x4947d0 (bank 0x66cd10, x 8, y ((0x7166a4 − 1) << 5) +
  0x85e768). Then 0x41e900(camera x, camera y + 0xb, 4, 3).
  - 0x4947d0 queues type-9 glyphs from the word table 0x4d80f8 (signed
    byte index, first byte read before the terminator test), skipping
    negative glyphs. The pen moves by 8, or by 5 after glyph 8.
- 0x9e2d84 = 0 clears the notice timer 0x4b56f8.
- Quit notice, when 0x9e2d84 = −1:
  - GameText row 14 (0x85f3c0) is centred: x = (640 − 0x4941f0 width) / 2,
    y = 0x1473 (large font).
  - Then 0x41e900(camera x + 8, camera y + 7, 2, 4).
  - A zero timer sets the music ramp 0x5492cf (0x489d51,
    `VolumeRamp::set`) to int16(0x507368 / 2) at speed 0.
  - The timer gains 0x90a26c.
- Surrender, when 0x9e2d84 = 1:
  - From 0xf0, row 15 (0x85f410) is shown the same way, with
    0x41e900(…, 5, 2).
  - A positive timer with 0x90a270 clear fades the music, plays sample
    0x859648 (0x46f640 at 0x71a088 volume 0x40) and sets 0x90a270.
  - 0xf0 sets 0x90aaf0 and 0x136 sets 0x9dbbf0.
  - The timer gains 0x90a26c.
- At 0x41a7b4, with 0x803c40 ≥ 1 and 0x4aee00 = 1, `power_up_drop`
  runs at 0x41a7d0. Otherwise the step continues at 0x41a9a3.

### Kill list, contracts and tech advance (0x41a9a3..0x41bb12)

Verified (`draw_contracts`, with the helpers `post_major`, `add_report`
and `rank_name`).

- 0x41a9a3 always draws r0 = main cursor & 7.
- With 0x803c40 > 1 and 0x9d6340[p] = 0, a player list follows.
  `check-player-list` compares `draw_player_list` at 0x41a9f0
  with seeded rows, without a network session.
- Kill list (0x41aada), when 0x83e4d0 = 2: for teams 1..0x834f88,
  starting at y = 0x66d194 + 0x84:
  - 0x4932f0(bank 0x83a340, byte 0x4afbd8[k] = 0,5,0,4,1,3,2,0, 4, y);
  - "%s %s %d" (0x4b7d1c) of the rank 0x4baf08[0x835260[k]], the name
    0x78b770[k] and 0x9d6b70[k], drawn at (0x10, y);
  - y advances by 9, or 12 when 0x5474a4 = 1.

  Then 0x41e900(camera x, camera y + 5, 5, 3).
- For each human player i in 1..0x803c40 (stopping if 0x83e4d0 = 2),
  with the state 0x9d6340, offer 0x9dbbd0, countdown 0x9e2550, payment
  0x9e2520, target team 0x90aad0 and building type 0x9e2d90:
  - New offer (0x41abfb): state 0, tech level 0xa23500 > 0, not rich
    (cash 0x834a00 ≥ 0x124f8 with 0x716d70 ≠ −1), (0x6df3b0 & 0x7ff) =
    0x7ff and 0x6df3b0 > 0xfa0 (unsigned).
    - countdown = 0x7e90; r1 = main cursor & 7; state = 0x4afbb8[r1] =
      1,2,1,2,2,1,1,3; r2 = (2 r1 + r0) & 7.
    - The target is (cash / 1024 + r1 + r0) % teams + 1. It skips i;
      past the last team it wraps to 1, or to 2 when i = 1.
    - While 0x85e7d0[target] is zero it steps on, at most 9 times. A
      target equal to i ends the offer with state 0.
    - Payment 0x7530. Type 3 becomes 2 with cash < 0xc350 or a zero
      0x70db96. State 3 pays 0x249f0. Then + 10000 × (r2 & 1).
    - State 1 picks the last building (0x805df0 rows 0..0x83a402) of the
      target, live, of type ≠ 0 and ≠ 6, stopping early when
      (r2 + k) & 3 = 2. Offer 1 and the building's type. With none it
      falls to the refusal below.
    - State 2: type 0, offer (r2 & 3) + 7.
    - State 3: offer 1 when 0x85e7d0[target] > 1, otherwise refusal.
    - Refusal: state 2, type 0, payment 0x7530, offer (r2 & 3) + 7.
    - With 0x716d70 = −1 and several players, a missing special unit
      (type 0x2a) sets the payment to 1.
  - 0x41af93: state 1 ends (state and countdown 0) when the count
    0x834a80[target × 80 + type] ≤ 0. State 3 ends when the target has
    no 0x85e7d0.
  - Payment 1 (0x41b1e7): every live special unit of team i posts GameText
    row 19 as the major message and report and sets the payment to
    0x3a98.
    - Otherwise, with 0x716d70 = −1, several players and no special unit,
      the payment becomes 1 and the local player gets row 19.
  - Offer panel (offer > 0, local player), at x = 0x66cdc8 and
    y = 0x66d194 + …:
    - Row 20 at y + 0x84.
    - By state, row 21 (target name, building name: 0x4bb7cc + 0x204 ×
      type, rows 83 and 85.. with "Foundation" for type 1 and null for 23),
      row 22 (offer, name) or row 23 (name). Another state draws an
      uninitialised buffer, so the port throws "Uninitialised offer text
      at 0x41b47e".
    - That line goes at +0x8d, or +0x90 when 0x5474a4 is non-zero,
      marked with 0x41e900((x >> 5) + 1 + camera x, camera y +
      ((y + 0x8d + wide) >> 5), 4, 1).
    - Row 24, or row 25 with the payment, at +0x96 (+6 when wide).
    - With several players, row 26 (name, row 240 + target) 9 or 12
      lower.
    - Row 27 of minutes and seconds (countdown / 60), replaced by row 28
      under two minutes, at +0xa8 (+0xb4 when 0x5474a4 is non-zero).
    - 0x41e900(camera x, camera y + 5, 6, 2).
  - Offer ≤ 0 (0x41b699), the contract ends:
    - The local player gets row 29.
    - 0x7f7e00[i] gains 3. When it reaches 0x4af830[tech] (5, 13, 23,
      35, 49, 99…), the tech 0x835260 rises.
      - Above 5 it stays 5.
      - Otherwise row 30 (name, row 197 + tech) goes to the report, and
        the local player gets row 31 (row 197 + tech) as the major
        message.
    - A payment other than 1 is added to the cash.
    - Payment 1 searches the first free 1 × 3 column right of the
      middle of the start box (0x773440..0x77b480, −6, clamped to
      15..0x6f; free = 0x8352f0 cell 1 and 0x6d3920 cell 0). The local
      player then calls 0x424c20 at 0x41ba61 with type 0x2a,
      the team, both cell coordinates shifted left five and cost zero.
    - Then state 0, countdown −1, payment 0.
  - A countdown ≤ 0 clears countdown, state and payment, with
    0x41e900(camera x, camera y + 4, 15, 5).
- The major-message posts keep a showing power-up message: they skip
  when 0x83a3f0 = 1, the new text does not start with the first 8 bytes
  of row 278 and the current one does. The duration is 300 + 2 × length.
  Report lines go to 0x90a5c0 as in the alerts, followed by 0x909500.

### End of the step (0x41bb12..0x41c81e)

Verified (`finish_step`; the probe returns through the epilogue 0x41c818).

- Building countdown (0x41bb12). For teams 1..7 with a positive
  0x9d5a24[team − 1] = k, rows j = k − 1, k + 14, … up to 0x83a402 that
  the team owns and that are live (+0, +8) are wrecked:
  - +0x7c and +0x80 become −1.
  - Unless the type is 6, 0x429de0(0x1d, team, +0x18 << 5, +0x1c << 5,
    −1, −1) creates an effect whose +0x88 becomes −1.
  - 0x42bd90(j, −1, 0x13880000) applies the damage.

  k then rises and wraps from 0x11 to 0. Word 0x4d858c becomes 0xe.
- 0x42bd90 with a building and no unit, while 0x71667c is one: if the
  building has hit points, a live owner (+0, +8), a nonzero type in mode
  0x83e4d0 = 1 and an owner word other than −1, and its owner is the
  local player (or a computer team above 0x803c40 when 0x4aee00 is one),
  the record 0x773410 (index, unit −1, amount, hit points − amount) goes
  to the command ring as type 0xe (length 0x9e2d80 = 0x26, word 0x668910
  = 0xe). The direct path at 0x42c009 is not reached here and throws.
- End countdown 0x90a264 (> 0): 0x4afbb4 = 0x1388.
  - Above 0xb4, 0x493150(0, (0xf0 − v) / 4) with signed truncation, and
    0x6df3d4 = 1.
  - From 0x3c to 0xb4, 0x493150(0, 0xf).
  - Below 0x3c, 0x41bc6d visits all 180 units and all 800 buildings
    with a team, regardless of the high indices or active flags. Remove
    units through 0x4210c0, clear non-HQs with 0x4207a0 and 0x420240,
    making a type 4 flash first when the index is nonzero modulo four.
    Each HQ keeps 0x200000 health and resets its team rectangle to
    (x−1, y−1, x+w, y+h). Sound 3 takes EBP−0x14 and EBP−0x10 shifted
    right by five, usually the loop counters left by 0x418626..0x418650.
    Finally clear 0x6e5b38, queue 0x493150(0, v/4) and set 0x6df3d4.

  Then v −= 0x90a26c; a negative result clears v and 0x4afbb4. 0x493150
  queues draw command 0x13 with words +8 and +10.
- "SendCurrentPackets()." and 0x401930. "UpDatePackets()." and 0x4011a0.
  Then 0x6df3b0 + 1, 0x753414 + 0x90a26c, and 0x4011a0 again.
- With key 0x71b424 (scan code 0x22) and shift 0x716632, a screenshot;
  with shift, control 0x803154 and key 0x71b41e (0x1f), frame capture.
  See [capture keys](#capture-keys). Shift with Escape (0x71b3e2)
  sets 0x7ffe50 and clears the
  key.
- "Update num left...": for team t = (0x6df3b0 & 15) + 1 ≤ 0x834f88
  (after the increment), 0x804700[t] = live units of team t in rows
  0..0x6e5b38 (+0 and +0xc words), and 0x85e7d0[t] = live buildings of
  team t other than types 6 and 14. Both are written only when changed.
- "Update winlose...":
  - With several players, 0x90a210[i] (ported, unreachable in single
    player) becomes one for another team that has units but no
    buildings once 0x6df3b0 passes 0xfa0 and word 0x672504 + 0xa0 × i is
    zero. It is cleared in mode 2, for a team with buildings, or before
    0xfa0. The local team 0x75ba10 gets the same flag under these rules
    with several players.
  - The local team 0x75ba10 without buildings and units counts
    0x92ab20; past 30 outside mode 2 it loses (0x9e2d84 = −1, 0x92ab20 =
    31).
  - Otherwise 0x92ab20 = 0, and the HowToWin type 0x835250 (forced to 3
    with several players or mode 0x719fa4 = 1) wins (0x9e2d84 = 1):

    | Type | Wins when |
    |---|---|
    | 0 | cash 0x834a00[local] ≥ 0x71a168 |
    | 1 | no live unit of another team |
    | 2 | no other team has buildings |
    | 3 | 2, and no other team has units; terrain 3 also counts live non-local units |
    | 4 | the 0x8349f0 escort units at 0x835040 are all at full strength; any lost unit loses |
    | 5 | 0x9d5ff0[local] ≥ 0x71a168 |

  - Mode 2 overrides the result: a win needs 0x9d6b70[local] ≥ 10.
- With 0x4b56f8 > 0x1e0 (the quit/surrender timer, zero without 0x803c40):
  - Single player outside mode 1: 0x8574f8 + 1 on a win, 0x835034 = −1,
    0x4b95e8 = 0x7b, 0x4b95e4 = 0 and 0x6e5a60 = 0.
  - Otherwise, on a loss once: 0x66da10 filled with 1, 0x672d80 with
    0xff, 0x994978 = −1, 0x6df3d4 and 0x83a3f2 = 1. Mode 1 is not
    reached by the probe.
- A nonzero 0x9d6310[local] counts up; past 50 it ends the mission
  (0x4b95e8 = 0x141 and the requests above).

Call trace pushes (0x40ccf0 and ten more) address 0x4e7358 +
(int16(0x507488) << 10) without masking; only the increment and the pop
mask with 63. Index 64 writes history slot 0 (0x4f7358). The game keeps
the index in 0..63, but the probe's 0x30 + scenario fixture reaches 64.

Not covered: the paused and remap branches (S1 has 0x7ffe50 set; remap
needs the status messages 0x417de6), a unit hit (unit screen boxes need
the draw callbacks and markers at 0x431993), a building row with +8
zero under the cursor and an area at map column zero. The following
sections and the continuous comparison extend this coverage.

### Fog animation

Verified by check-mission-loop. 0x41d1b1 pushes the bank pointer at
0x763370 and calls 0x495bb0 (448 FPO bytes, 40 local bytes, four
argument bytes). Four dword phases are 16.16 fixed point:

| Address | Update | Role |
|---|---|---|
| 0xa57564 | add 0x4000, AND 0x7fffff | first view column |
| 0xa57568 | AND 0x7fffff | first view row |
| 0xa57558 | add 0x6000, AND 0x7fffff | second view column |
| 0xa5755c | AND 0x7fffff | second view row |

Each phase is shifted right 16 (SAR on a masked, non-negative value),
giving 0–127. The low five bits are the pixel offset within a tile and
the next two bits the tile. The destination is the bank address plus
the bank's first dword (0x495c7f). For tile row i and column j
(both 0–3, row-major), the routine skips four header bytes and writes
32 × 32 pixels. Pixel (u, v) is (A + B) >> 1 where A is the 160-wide
image at 0xa57560, row ((row phase + 32i) AND 127) + v, column
((column phase + 32j) AND 127) + u, and B is the same image read
transposed: row ((second row phase + 32j) AND 127) + u, column
((second column phase + 32i) AND 127) + v. The 160 × 160 image built
by 0x495ae0 repeats the first tile row and column, so no read wraps.
The 16 written tiles are contiguous from the first tile's offset.
`FogScroll::animate` in `source/core/fog.cpp` also handles the
reduced banks. 0x4104e5 builds the 160 × 160 image with 0x495ae0
before 0x4104f3 calls 0x408730, which changes the dimensions in
place to 16 × 16. 0x495bb0 still writes 16 sets of 32 × 32 pixels,
skipping four bytes each time. `check-panels` compares all bytes of
the banks and all four phases on two consecutive updates from four
initial states per load. Skipping res=1 animation changes byte 140.
The [later GUNANIM reads](#mission-graphics-after-the-flags) remain mapping-dependent.

## Reset after briefing

Verified by check-mission-reset from 0x40f504 (return from 0x40e820)
to 0x40f743 with dword 0x4b5658 nonzero. The enclosing 0x40f2d0
has no FPO start record. The 32-byte 0x407ec0 takes four argument
bytes. For argument one, it writes word 0xa06fd0 as zero if word
0x4aebe0 is zero and one otherwise. The caller sets dwords 0x4aede8
and 0x9d6b6c to one and word 0x71667c to zero. The alternate branch
increments 0x90a278 at 0x40f530 before the [progress draw](#loading-bar)
at 0x40f550. The primary surface is verified at unlock.

At 0x40f59e the adjacent dwords 0x4af8f8 and 0x4af8fc become 5000
and zero. The stores at 0x40f5c0–0x40f632 clear twenty columns in
index order, eight dwords each. The ninth entry seen by the object
code at 0x9d5a40 survives. The two groups in MissionReset flank
the existing ObjectWorld column at 0x9d5a20. See checks/mission_reset.s
for the ordered bases. Dwords 0x9e2514, 0x4af814, 0x90a264 and
0x83e4d0 become zero and 0x9094ac becomes -1.

The loop at 0x40f68d–0x40f6b5 sets both 180-dword arrays at
0x9d6880 and 0x9d6010 to -1. It clears only unit +8 (dword) in
each 0x6d0-byte row at 0x67fe10. The game clears 32 bytes at
0x8042d0 and uses six consecutive effects draws at 0x40f6ea
for bytes 14–19. Each value is (entry AND 3) minus four, stored
as a byte. It clears twenty dwords at 0x87a3a0 before building
the lookup at 0x9d5ef0. No gameplay meanings are assumed for
the remaining unnamed columns.

## Following the offset loads

Verified in [check-mission-reset](qemu-probe.md#reset-after-briefing).
With progress suppressed, the
branch at 0x40f956 leads to 0x40f9c6. The signed comparison of
word 0x803c40 against one splits the stores at 0x40f9ef. Both
paths leave 0x507478 and 0x80315e equal to one and dword 0x4afbe0
equal to three. Word 0x71b5f8 takes 0x507490 unless 0x5474a0 is
one, which forces zero. 0x40fb07 clears the object flag 0x6df3d4.
0x40fbdd replaces 0x803c40 with word 0x4e7350 before the call at
0x40fbfa. Capture the old and new values separately.

0x467d80 has 496 FPO bytes and no arguments. The seven iterations
at 0x467d91–0x467e50 use the difficulty word at 0x507484. They
write ten times difficulty and its negation as words at 0x8753d0
and 0x875160. The dword at 0x5bb500 uses signed division of
(20 minus sign-extended difficulty) times ten by 20. Calls to
0x40ca30 consume three main cursor draws per row. The 12-byte
rows at 0x5bbce0 receive 200 plus remainder 100 at +0, 10000
plus remainder 20000 at +8 and 5 plus remainder 5 at +4, in
that order.

0x467e83 clears the first dword of 50 rows at 0x666628, stride
32. 0x467e90 sets the list head 0x665680 to 0x5bdbf0. The loop
at 0x467e9a links 6867 records of 100 bytes via their first
dwords, replacing the last link with zero at 0x467f0e. Check
dirty records because +8 is preserved and +54 is a byte store.
The seven 32-byte records at 0x5bbd40 keep the word at +6 and
receive -1 at +28. Their consumer remains unknown.

## Clearing mission records

Verified with the same two passes. The store at 0x40fbff clears
dword 0x4d857c using ESI preserved across 0x467d80. With progress
drawing suppressed the code resumes at 0x40fc74. Each of 800
buildings at 0x805df0 (stride 0xe0) loses dwords +0 and +12.
The second pass over 180 units at 0x67fe10 clears words +0 and
+0x65c, sets word +0xd6 to -1 and clears dword +8 again.

0x40fd13 clears 55 pairs of words at 0x716770 and 0x835060.
0x40fd52 sets only the first word of each of 13 records at
0x6e75c0 to -1 (stride 0x2ef4). The first pair of 128×128
byte grids at 0x6d3920 and 0x83a4d0 is cleared together at
0x40fd96. This overwrites the coordinate types in MapGrids.
A second loop clears 0x7f7e30, 0x7fbe50 and 0x78bdd0 together
at 0x40fe6a. Finally 0x40feb6 writes 9999 to 200 dwords at
0x9098b0. The comparison ends before 0x40ff40.

## Fresh mission graphics

Verified with check-mission-palette. The call through 0xac44a0 at 0x40ff45 writes
GetLocalTime output to 0xa134e0. After setting word 0x7ffe50 to
one, the game skips 0x433a60 if word 0x835034 is -1. The [slot comparison](#live-saves-and-restores) covers this call.

The slot interpretation is supported by the filename format at
0x4b6994 used by 0x40e217 and the selection at 0x40e325. The
latter accepts DI only after rejecting -1 and 600 and checking the
slot word equals one. 0x433a60 logs LoadGame at 0x433aa0 and uses
the SAVE%d.SAV format at 0x4b826c before fopen at 0x433ae6. Both
0x40f4b2 and 0x40ff65 reach it. For a fresh start use the -1
sentinel set at 0x40d960.

With the sentinel and progress suppression, 0x40ffe4 selects the
Loading Graphics string at 0x4b7bc0 for the 64-slot log. The CRT
routine at 0x49d4c0 (254 FPO bytes, 12 argument bytes) tests for
NUL and pads like strncpy. The first 256 bytes change and the
768-byte tail survives. 0x41001a clears 0x4afbe4.
0x410037 formats GFX/pal%d.col with signed terrain plus one.
For terrain 2 and mission 3, 9 or 12, 0x410073 rewrites the
filename using 1 before 0x4081a0 (448 FPO bytes, four argument
bytes). The installed files use its loose-file branch. At 0x4082ce
it calls 0x407fa0 (208 FPO bytes, four argument bytes). With word
0xa06fd0 clear it uses GlobalAlloc and zeroes the region. Otherwise
the signed capacity at 0xa10c24 must exceed cursor 0xa06f9c plus
size for an arena hit. A miss calls GlobalAlloc without clearing.
Full-file mmioRead replaces all bytes in these cases. The allocator
adds size to 0xa10c28, appends origin, address and size to arrays
at 0xa10cb0, 0xa06fe0 and 0xa0be00 and increments word 0x4aebdc.

See [palette processing](data-formats.md#terrain-palettes-and-xfd).
FPO lengths and parameter bytes are 320/4 for 0x4970f0, 592/12 for
0x496ea0, 192/20 each for 0x496d20 and 0x496de0, 224/4 for
0x497ec0 and 160/4 for 0x493b60.

## After the terrain banks

Verified with progress suppressed for the asset pass. At 0x4103b9 dword 0x4b564c selects the
asset pass for value one. The other branch at 0x4131a8 loops 51 times through
the progress check, rejoining at 0x41324e. On entry to the asset
pass, 0x4103ca, 0x4103f0 and 0x410416 load pan1.bim, panelsh.bim
and cardpan.bim into 0x719fa0, 0x668ce0 and 0x6724a4. Each sets
0x4aebe8 to one and replaces the pointer with the return value
of 0x408480 (688 FPO bytes, four argument bytes). At res=0
that routine returns its argument unchanged at 0x40849c.

0x4104ae uses snowfog.bim for terrain 1, indfog.bim for terrain 3
and foggy.bim otherwise. The caller saves the pointer at 0x763370.
0x495ae0 (192 FPO bytes, four argument bytes) calls 0x49d370
with 25600 and stores the result at 0xa57560. It copies a 5 by 5
grid of 32-pixel squares to a 160-byte pitch before 0x408730 can
modify the bank at 0x4104f3. Source index is (row AND 3) times
ten plus (column AND 3) at 0x495b1e–0x495b30. The allocation and
release pair 0x49d370 and 0x49d3f0 have FPO sizes 20 and 24 and
one argument each. The probe calls 0x495ba0 after capture and verifies the released pointer.

Verified through 0x410e04. After fog, the next five sprite banks
are fogwar3, msgblank, toppanc, emer and radarout. The four font
loads ending at 0x41081e bypass sprite reduction. Nonzero resolution
selects fontsml, fontbgl and fontbg2l while infont stays fixed.
0x41081f begins the pointer banks. 0x410b65 selects incards for
terrain 3 and cards otherwise. The six rank pointers descend from
0x9d5a68 to 0x9d5a54. At 0x410d00 word 0x5474b4 selects the icon
group. With side zero, 0x803438 receives icons1 on terrain 3 and
iconsr elsewhere, followed by iconsb and iconst at 0x6ce120 and
0x6dd204. With side one the corresponding names are icons2,
iconsr1, iconsb1 and iconst1.

Verified with progress suppressed. 0x410e05 branches
to the bars load at 0x410e7c. At 0x411058 boom bypasses 0x408480.
0x4110bb selects id or idl by resolution. The flag array starts
at 0x839310. The blue file is loaded separately for slots 1, 0
and 7 in that order (0x4110dd, 0x411149 and 0x41115b).

## Mission graphics after the flags

Verified in the contiguous arena. At 0x411620 dword 0x753854
equal to one loads capital.bim at 0x853024 and sets 0x6dd2d0
and 0x6dd190 to 180 and 279 before reduction. Zero skips these
writes. At 0x411c08 terrain 3 selects blood.bim, otherwise trail.bim.
SPIDER.BIM uses the [VCLZ decoder](data-formats.md#vclz-graphics).
At res=0 the asset pass reaches 0x41324e. Repeated filenames have
distinct allocations, including mbtank.bim. At 0x413115 the final
0x408480 call passes through the value at 0x70db58 unchanged.

Verified at res=1 through the file boundary and the end of a supplied arena.
0x4129a1 loads gunanim.bim (30,522 bytes) at 0x71669c. After
supertop.bim and cgun.bim load, 0x4129df and 0x412a0a both fetch
0x71669c again. 0x4084ad reads a signed last index using the most
recent file size minus four. In the arena these reads land at
offsets 7716 and 3638 in supertop.bim. The first value is
-2054781049 and skips the loop. The second is 1246580302. After
another pass over entries 0–31, entry 32 aliases the first sprite
header. Its pixel offset 224 and twice-halved height 10 form
655584 as a dword. With only the file mapped both sides stop at 0x4084d1.
With the rest of an 8 MiB arena zeroed the header has height zero.
The following offset 65536 reaches supertop.bim and its height 35670.
Entry 47 reinterprets offset one as a header. 0x4085d8 and 0x4085e0
read a pair one byte at a time, so stores earlier in a run survive.
See the [controlled comparisons](qemu-probe.md#reduced-graphics-with-controlled-mappings).
Native placement in separate allocations remains unknown.

## Mission overlays

Verified with progress drawing suppressed. 0x41324e clears word 0x834f8a and fills
40-byte filename slots at 0x803440 plus two word tables at
0x71b350 and 0x756860. 0x4133e0 sign-extends terrain to select
the first overlay, loaded at 0x4133f2 into 0x70e360.

0x413257–0x4133df writes slots 2, 1, 0, 3, 9, 7 and 8 in order,
copying exactly 17 bytes per name including the terminator. The terrain
order 0–3 selects overlay3, overlay2, overlay1 and overlay4. Pointers
go to slot zero of 0x70e360 regardless of terrain. Slots 9 and 7
load overlayx and overlayy. Only terrain 3 loads dooranim into slot 8
and gfx\fan.bim into slot 10. The fan uses a literal path and leaves
its filename slot untouched. Each bank passes through 0x408480.
0x413543 tests 0x4b5658 for one and returns AX zero via 0x416d6a.

Consumers (verified through DrawBits, [Drawing passes](#drawing-passes)).
0x43050f reads slot zero. 0x430540 and 0x430547
sign-extend both table words indexed by terrain. For terrain 3 and
zero-based sprite 152, 0x430561 selects slot 10 and 0x430574–0x430582
use its words 88 and 79 and the low three bits of 0x6df3b0. The
caller at 0x4515f5 sets the asset flag to one before 0x451646, then
clears it on the AX-zero path at 0x451650. The skip case in the probe
tests a branch independently of its reachability in a normal campaign.

## Loading bar

Verified for the first post-briefing redraw before 0x40f599.
0x40f550 clears 292 by 8 pixels at (24,376). 0x40f591 draws
at the same origin with width signed(292 × count) divided by 72,
truncating toward zero after the 32-bit product. The two endpoint
colors share red 2 × (100 − count) and green 20 + 2 × count.
Blue runs from 0 to 45. No width clamp occurs at count 72.

0x494850 (64 FPO bytes) forwards ten dwords to 0x497290 (608
bytes). Null 0x4d8a24 or null pixels skip the draw. The stride is
1280 bytes. Each row starts at the left color. The three IDIVs at
0x49739f, 0x4973c6 and 0x4973ed form signed 16.16 steps toward
the fixed right color using width as divisor. 0x49740f reads
only the red bit count for all channels. On RGB565 all components
shift right three bits, then left by 11, 5 and 0 respectively.
Word 0x9e2570 equal to one returns before the first write. Unless
the sum of the six arguments wraps to zero, each new row increases
the starting red by one and green by two at 0x4974b9–0x4974be.

Verified flip chain with scripted cursor and surface locks. 0x494060 (112 FPO bytes) calls 0x450bf0
(112 bytes) then 0x493f20 (320 bytes), all without arguments.
With 0x4b95d8 clear, 0x416f60 increments 0x8564ec and 0x7533c8
and GetCursorPos at IAT 0xac45bc supplies coordinates adjusted by
0x4b95fc and 0x4b9600 into 0x8746f0 and 0x8746f4. 0x493f46
unlocks 0x4d7dc0. If it equals 0x4d7dbc, 0x493f7b locks the
primary surface at 0x4d7db8. With both offsets 0x4d7de4 and
0x4d7de8 zero, 0x494028 copies 76800 eight-byte groups before
unlock. 0x49409b locks the back surface again and 0x4940be
calls 0x496140 with the pixels and zero. The 0x40e83c store disables the
software cursor. Failed locks and cursor drawing remain unverified.

With nonzero offsets the original advances the destination by
abs(0x4d7de4) groups and abs(0x4d7de8) rows and reduces the
copy count by the same total. Both signs leave the source at
its original base. The loop at 0x494028 copies a single span,
so a horizontal shift carries pixels across row boundaries.
0x496140 (1696 FPO bytes, eight argument bytes) updates the
active surface pointer at 0x496168 before its null second
argument selects the return path.

The first eight flips are 0x40f599, 0x40f88b, 0x40f926, 0x40f9c1,
0x40fac8, 0x40fc6f, 0x40fe38 and 0x40ff3b. The middle three
offset file pairs each precede their own redraw. The final three
show the pool reset, first grid clears and remaining grid clears
in sequence.

## Visible graphics and sound-disabled loading

Verified by `check-loading` from 0x40f504. The initial counter is
zero as at 0x40f2ef. After eight reset flips, 0x40ff6d increments
before the graphics log. Counts 10–13 present after COL, XFD,
terrain filename selection and tile reduction respectively.
Terrain 3 then loads the three troop banks. The asset pass draws
51 times between 0x410437 and 0x413128. Three consecutive updates
at 0x4114b3, 0x41152e and 0x4115a9 occur without an intervening
load. The alternative loop at 0x4131a8 also draws 51 times. Both
reach 65 after the overlays at 0x4134cc.

Single player avoids 0x40c320 at 0x413565. With 0x4d85a0 zero,
the music and sample load calls are skipped. 0x41356d and 0x4136f3
still draw on either side of the music log. 0x41376a–0x414a1e
populates all 78 effect names and channels before the next draw.
0x414a95 clears 100 dword handles at 0x859590. The effect and
palette log writes at 0x414adb and 0x414cf3 use CRT strncpy
(0x49d4c0, 254 FPO bytes, 12 argument bytes). Each writes 256
bytes at a 1024-byte stride, then increments the word at 0x507474
modulo 64. 0x414d0d clears 0x4afbe4. Draws 69 and 70 bracket
[shade generation](data-formats.md#mission-shade-tables).

### Visible campaign audio

Verified in the G1 loose-file fixture from 0x413554 through
0x414e7d. The 0x4d85a0 == 1 branch calls 0x46f580 and loads the
formatted module via 0x46f810 before setting 0x4b95ec. At 0x414b2b
each 0x46f9f0 result goes into the corresponding 0x859590 slot.
The two additional draws at 0x414b4a and 0x414c14 bracket the
click loads at 0x414bc6 and 0x414bd8. The FPO records give
0x46f810 and 0x46f9f0 one four-byte argument apiece. At 0x414ca0
the caller passes the configured mix type and rate to 0x46f5d0
(eight argument bytes). The first frame with the device active is
the draw before shade generation. Playback stays off.

| Frame | Module loaded | Sample count | Device active |
| --- | --- | --- | --- |
| 66 | no | 0 | no |
| 67–68 | yes | 0 | no |
| 69 | yes | 78 | no |
| 70 | yes | 80 | no |
| 71–72 | yes | 80 | yes |

The original stores sample pointers. The core represents each valid
pointer by its one-based bank index and keeps null slots zero.
Native timer placement relative to the flips remains unknown.

## Mission screen and initial deck

Verified on the two scripted single-player routes in
[check-loading](qemu-probe.md#visible-mission-loading). At 0x414e83
the caller sleeps 750 ms. The mode path calls 0x494a50 (returns one)
and the empty display routines 0x4948d0, 0x494ac0, 0x494ad0 and
0x4948e0. Only the reduced mode sets 0x4d8578 to one. At 0x415028
all 768 COL bytes shift left by two in place. 0x493060 clears
153600 dwords when the back buffer exists. After the flip at
0x4150a9 even the 320×240 branch sets 640×480 at 0x4150bc.
0x494900 sleeps 16 ms and tail jumps to 0x450bf0. One wait precedes
the flip at 0x415287, followed by two clear/wait/flip/wait passes.

0x4152b6 starts the variable log and sparse initialization of 19
dwords at 0x9e37c0. The 128×128 word grid at 0x83e4e0 starts filled
with the last tile index from 0x835030. In each band the inner loop
runs down each column. Rows 0–19 and 21–40 share the counter at
0x7ffe50 across the gap. Each write precedes increment and signed
clamp. Row 20 retains the fill. Use as an alternate tile layer is
inferred from the swap with 0x773450 at 0x438a95.

0x41553d selects the player fields using 0x4e7350 and 0x719fa4.
0x415586 reads GetTickCount and 0x415590 calls CRT time(NULL)
(0x49c690, 261 FPO bytes, four argument bytes). The low 12 bits of
the wrapping sum go to 0x834f84. At 0x415611 both table cursors
take its low ten bits. 0x415646 clears the first dword of all 800
building records. 0x4156af fills the 8×8 words at 0x75ba20 with -1.

0x4156cb draws once from the main table for 99–114 passes over
the 64 words at 0x4afa58 (installed PE offset 0xad658). Each pass
visits indices 63 through 1. Unsigned DIV at 0x415720 uses the
current index as divisor, so every swap draws a strictly earlier
index. The deck persists across both starts. 0x41577b clears
0x4afadc then 0x4afad8. The latter indexes the signed word read
at 0x4158b8 and wraps at 64. See [Opening hands](#opening-hands).

## Opening hands

Verified by [check-loading](qemu-probe.md#visible-mission-loading)
from 0x415785 through 0x415d3d. The word at 0x834f88 bounds the
one-based team loop. 0x803c40 bounds the smaller player loop.
0x415804 deals three rounds in slot order into eight-word rows at
0x75ba20. In a one-player campaign (0x719fa4 zero), side 1 mission
2 skips the team at 0x668ccc. Terrain 3 writes card 24 only for
teams through 0x803c40 and leaves the deck cursor unchanged.

For other terrains the signed deck word indexes dwords at 0x4af978.
Nonzero excludes the card. Bit 0x40 at 0x4c20d0 + 12 × card excludes
it for teams above 0x803c40. Rejected and accepted cards advance the
cursor modulo 64. At 0x41594d a single player gets 4, 32 and 3 in
place of 15, 17 and 18 respectively. The other branch replaces 42
and 45 with 4 and 32. The installed tables and deck supply these
indices. No additional random draw occurs during the deal.

0x415a0e clears 80 temporary dwords at EBP-0x2b0 for each player.
It counts the first five slots except -1. For an over-limit card
(signed word limit at 0x4af908 + 2 × card), 0x415ae1 tries up to
20 candidates, sharing a separate cursor at EBP-0x24 across slots.
At 0x415b00, 0x415b07 and 0x415b0e the decrement, store and
increment all address the original count using EAX. A successful
candidate leaves its ID plus one in that count. The hand retains
the card and the substitutions run again.

Three one-player campaign cases bypass both loops. 0x415b9e selects
a preset at 0x4afadc. 0x415c22 clears three slots per team before
writing five words to the local row and clearing the selector.

| Side | Mission | First store | Cards in order |
|---|---|---|---|
| 0 | 2 | 0x415ca0 | 0, 4, 12, 34, 21 |
| 0 | 4 | 0x415cd5 | 2, 28, 8, 14, 0 |
| 1 | 3 | 0x415d0a | 1, 22, 3, 4, 34 |

## Team defaults

Verified through 0x415ea2. 0x415d43 sets 0x6df3d4 and 0x852b14
to one. Ten words at 0x71b5e0 become -1. 0x415db6 initializes
eight entries in each of eight word arrays. 0x668900 copies
0x8042fc into every entry. 0x415e06 writes 25000 to 0x6ccad8.
Its use as starting cash remains unverified. Signed difficulty
at 0x507484 selects 0 through difficulty 2, 1 through 6 and 2
thereafter at EBP-0x30. EBP-0x24 becomes one.

In a one-player campaign, side zero sets the pointers at 0x4b0cac
and 0x4b0cb0 to 0x863ab0 and 0x863b00 and bytes at 0x4b0ca1 and
0x4b0ca2 to 59 and 10. Side one reverses both pairs. Name use is
inferred from 0x415ef0 and the CRT sprintf call at 0x415f00.
The port preserves the installed table outside the changed fields.

The eight initial pointers at 0x4b0ca8 resolve to GameText rows
240–247 (0x863a60 through 0x863c90 at stride 80 from 0x85ef60).
The installed rows 241 and 242 read Blue and Red. The format at
0x4ae424 is %s.
The [team comparison](#team-initialization) now loads GameText
through 0x450cb0 before the mission starts.

## Team initialization

Verified at 0x4166e0 by [check-loading](qemu-probe.md#visible-mission-loading)
on two single-player routes, with four more fixtures through 0x4166c1.
The 0x415ea3 loop executes eight times regardless of team count.
At 0x415f00 CRT sprintf (0x49c430, 103 FPO bytes, eight fixed
argument bytes) writes the GameText string into a 128-byte row at
0x78b770. With multiple players, rows 1 through the player count
then take strings at 0x9e6e60 with stride 32. Mode 0x719fa4 equal
to one also replaces row 1. Short replacements leave the old suffix
after the terminator. Only a two-team one-player campaign sets
0x70db60 row 2 to five. Campaign side words at 0x6df140 switch to
the opposite side above the player count.

Each row takes three main-table draws with masks 3, 31 and 31.
0x415ffa adds one and the first draw to the map difficulty at
0x8046ec. The sum wraps as a word before a signed upper clamp
to ten at 0x41600d. This level at 0x66d3b0 contributes to
0x7fbe30, including a signed half rounded toward zero. Twice the
third draw minus the row goes to 0x7f7df0. Rows 1–6 alone consume
a fourth draw masked by seven at 0x416156. Values 2 and 3 can
spend the single allowance at EBP-0x24 for a 2 at 0x6df3c0.
Value 5 can spend one unit of the difficulty band at EBP-0x30
for a 1. Other outcomes store zero. Rows 0 and 7 retain prior
words. Each row takes eight more draws at 0x41629f, even for
columns zero through the player count whose results are replaced
at 0x4162d8. The word matrix at 0x753440 clamps to 0–10.

After 94 draws, 0x416348 fills 80 words at 0x83a410 from the low
bytes of the next 80 draws. The effects cursor stays fixed.
0x4163be resets five 8×80 word tables, using -1 for 0x852b20.
0x4164b8 clears twelve rows at 0x67fde0, writes -1 to 12×40
words at 0x66cdd0 and traverses 0x6cc880 by columns at stride 24.
0x4165d3 clears only ten words per row at 0x853050 and 0x6df3e0
(strides 80 and 100 bytes), and one word per 0x510-byte record
at 0x75baa0.

The starting amounts at 0x834a00 begin at 25000. For rows above
the player count, signed 0x507480 greater than zero adds 2000
times (level + 1), plus 1000 per map difficulty point above five
at 0x416219–0x41625a. At 0x41665e the caller adds 500 times map
difficulty to 0x6ccad8 and copies that dword to player rows 1
through 0x803c40. Single player resets 0x75ba10 and 0x668ccc
to one. The amounts are verified at this boundary. Later mission
overrides and the displayed cash balance remain unverified.

0x4166c6 and 0x4166d8 call 0x40c310 (16 FPO bytes, four argument
bytes, immediate RET). Between them 0x4166ce loads the
[installed rules](data-formats.md#unit-building-and-dependency-tables)
through 0x402390 on both consecutive mission starts.

## First single-player command update

Verified by [check-loading](qemu-probe.md#visible-mission-loading).
0x4166e0 skips 0x40c320 in single player. Both queue indices
0x66ccf0 and 0x834f94 and dwords 0x4af798 and 0x4af79c become
zero. 0x41673a clears 128 words at 0x66d910, 128 dwords at
0x9d63b0 and eight dwords per row at 0x9d49f0. Only the first
six 0x9d63b0 entries receive 999. 0x4167b2 clears byte zero of
each of 64 records at 0x671a20 with stride 42. 0x4167fe clears
only byte zero at 0x79fdf0 + 44 × (64 × row + column), walking
128 rows per column. Both arrays retain the other bytes.

0x41682e calls 0x4010d0 (208 FPO bytes, no arguments). The two
128-dword arrays at 0xa55c00 and 0xa549f0 clear first. For each
of 128 turns the target sets eight dwords at 0xa539f0 to -1 and
eight at 0xa54c00 to zero. It clears the 0x600 bytes at 0xa239f0
for that turn in eight passes of 48 stores at stride 32. After
the scalar resets it clears 128 dwords at 0xa55e00 and 128 groups
of eight at 0xa56010. 0x40118e clears 0x4aea58.

0x41689c sets 0x90a26c to 20 and local row 0x668ccc to one.
0x401930 (1024 FPO bytes, 16 local bytes, no arguments) writes
20 at 0xa549f0 only when 0x4aee00 equals one. Both paths clear
the dword at 0x9e2db0 and branch at 0x4019b0 to 0x401bff because
the queue indices match. The record at 0x9e6400 starts with
51 7f 00 14 in hex followed by seven zeros, preserving byte 11.
0x401cfa and 0x401d00 write zero and one respectively at index
one of 0xa539f0 and 0xa54c00. Single player skips 0x40c170
and leaves the turn at zero. The 0x41d04f call and 0x41d054 frame
mark occur only during network setup, skipped at 0x41cfdd in single
player. This multiplayer loop remains outside the comparison.

Nonempty queues (verified from 0x41be7b, `MissionCommands::send_packets`)
move at most six entries (three with several players) while 0x834f94
differs from 0x66ccf0. For each, at the tail entry 0x671a20 + 42 × tail:
- The entry's byte 1 takes the turn 0x67fd94. The packet 0x9e6400 gets
  0x51, the type, the turn and the count so far, plus the 0x26 payload
  bytes at +4 when the type is nonzero. With several players 0x40c170
  sends it (not ported).
- The count rises and 0x4af798 falls.
- Dword 0xa239d0 + 4 × (local + 8 × (48 × turn + count)) becomes one.
- The entry is copied as type, local, word count − 1 and the payload to
  0x79fdf0 + 44 × (64 × turn + 0x66d910[turn]), and the same to 0x92ab60
  + 44 × (8 × turn + 0x9e2db0[turn]).
- 0x66d910[turn] and the tail advance modulo 64, and 0x9e2db0[turn]
  rises. The next 0x92ab60 entry's type byte is cleared.

The closing packet then carries the count in byte 6, and 0xa539f0 the
count.

0x4949d0 and 0x4949e0 (16 FPO bytes each) return immediately.
0x4168da calls CRT strncpy to append SetupMission() to the log.
0x4168f9 calls the empty 0x40c310. The probe snapshots state at 0x416907
then resumes the push and call to 0x403350.

## SetupMission profile and positions

Verified on all 39 installed G, B and M sections using
[check-loading](qemu-probe.md#setupmission-profile-comparison).
The guest supplies Windows profile API results from the installed
language-zero file. Native profile parsing remains unverified.
0x403350 has 6640 FPO bytes, 516 local
bytes and four argument bytes. Two calls to 0x40ca00 at 0x403365
and 0x403376 precede the profile reads. 0x403433 chooses G or B
from the side and 0x403455 substitutes M for multiple players or
0x719fa4 equal to one. The Map default at 0x403485 is zero here.
0x4034af reads Difficulty with default nine into 0x8046ec and
0x507484. 0x4034c3 clears 80 words each at 0x83a350 and 0x70db80.
BAvail and VAvail set words in the latter and former respectively
for each nonzero character other than ASCII 0. 0x4035b2 reads
TechLevel with default 999. The overrides from nonempty BAvail
and VAvail strings remain inferred.

The installed profile has no BAvail or VAvail keys. GMission 3
selects map 14, difficulty 3, TechLevel 3. BMission 3 selects map
22, difficulty 3, TechLevel 3. MMission 3 selects map 52, difficulty
7, TechLevel 9. Split sections only on a bracket at line start.
At 0x4035cd the M path overrides TechLevel to 9, 6 or 4 for
0x9d6330 values 0, 1 or 2. Dword 0x92ab5c equal to two forces
zero for all sections. Unless the final value is 999, 0x403628
and 0x403652 read a column from the installed tables at 0x4addc0
and 0x4ae0e0 with stride ten. The inclusive pointer comparisons
select 23 building and 44 vehicle entries.

0x40367c–0x403893 loads HowToWin (default 3), four data words
of 32 bits and three entries each for TriggerType, TriggerVal,
TriggerEffect, TriggerData and TriggerTime (defaults zero). The
HowToWin data addresses in order are 0x71a168, 0x71b328,
0x71b324 and 0x71b32c. The middle pair reverses memory order.

0x4038b2 reads StartCash with default 25000. On the M path,
0x9d5ae4 values 0–3 replace it with 15000, 30000, 50000 or
75000. At 0x403919 a zero technology level clears this amount.
0x403927–0x403937 overwrites 0x6ccad8 and all eight dwords at
0x834a00. Starting one row above 0x803c40, the caller adds
AIXtraCash and writes 60 times AICheatCount at 0x7533e0. More
than one player forces both contributions to zero. This is the
profile stage. Unit placement can change cash again at 0x403e12.

One player and 0x719fa4 zero take the campaign branch. CRT rand
at 0x403a00 (0x49c540) selects a pair numbered 1–4 from its low
two bits. After storing the selected words at ESP+0x18 and +0x1a,
the loop reads all four StartX and StartY pairs into slots 1–4
of the dword tables at 0x6dd210 and 0x6dd250. The other path
reads six MStart pairs at ESP+0xc4 and +0x54 indexed from one.
0x403bcc consumes 36 main-table draws masked by one. For every
ordered pair including self-pairs a zero swaps the coordinates.
Only the saved pair is sign-extended from words. 0x403c2f uses
the local team index to select the position before 0x403c5b
copies slots 0–5, including two incoming stack values. Slot 6
in the global tables remains untouched.

0x403c85 subtracts 10 and 7 from the selected words, clamps
negative results to zero and caps each at 127 minus the signed
view extent. The camera fields at 0x7168ce and 0x71693e are
mirrored at 0x859528 and 0x85952a. Campaign code sets 0x834f88
to the player count plus NumAIs (default one). Both paths cap
the signed word at six and reach 0x403d6f.

## Starting vehicles

Verified through 0x4040f7 by [check-startup](qemu-probe.md#starting-vehicles).
The 30 installed campaign starts call 0x424c20 a total of 153 times.
0x403dae reads PVStart. Each byte minus ASCII zero gives the count
for the corresponding type. Before each attempt 0x403e12 sets
0x6ccad8 and the local 0x834a00 balance to 200000. Search starts
at (32 × start X − 176, 32 × start Y − 80) in pixels. Test
0x8352f0 for one and 0x6d3920 for zero at the same x-major cell.
Advance 64 pixels to the right after rejection or acceptance.
After six columns reset X and advance 64 pixels down. Column and
position persist across type changes. Side one reads the type
from 0x4adb38 at stride four. 0x403e82 passes type, local team,
pixel X, pixel Y and zero cost to 0x424c20.

The M loop at 0x403f85 reads each player's shuffled coordinate
pair and starts 48 pixels above the center instead of 80. There
is no terrain or occupancy check before 0x404096. The side word
at 0x6df140 controls translation per player. Variant two replaces
the counts with 44 bytes from 0x4ae5fc. This was verified with
three players. When there are additional teams and the variant
is different, 0x403f6d first calls 0x421d40 to place bases. It uses
the shuffled X minus two and Y minus one, setting 0x4adb30 during
each call and crediting the additional team 200000 beforehand.

### Immediate creation

0x424c20 uses a frame pointer and has no FPO entry. The caller
cleans up 20 bytes. The last return at 0x425816 precedes the
next prologue at 0x425820. The verified path has 0x71667c zero,
0x6e5a60 zero and ordinary unit types. 0x424c78 tests just the
low byte against 43. 0x424c97 divides 180 by team count. AI teams
use 8 × (difficulty + 1) as their limit. The local limit path
sets 0x773408, copies GameText row 282 to 0x6df1b0 with CRT
strncpy length 500 and sets timers 150 and 15. Type 38 on side
one becomes 43 before the high byte is split off.

0x424d67–0x424d9a excludes the last entry in each partition.
Single player checks slots 0–176. The word at +0 and dword at
+8 must both be zero. 0x424dd6 reserves the slot with signed
0x803c48 plus ten. The selected index travels through 0x4b5650,
which returns to -1 at 0x4250ce. Success returns AX zero and
failure AX one. The caller discards that result.

0x4250fd increments 0x804700 and counts types zero and one at
0x672d60. Type totals at 0x6724b0 and serials at 0x6df3e0 use
strides 80 and 50 words. Save call sites 0x433004 and 0x4331f6
establish 800 bytes for the serials and 20 bytes for the
flag-two list at 0x835040. The earlier clear at 0x4165d3 only
touches the first ten entries of six serial rows. 0x425160
stores the new serial at unit +14. 0x42520e links the member
before the fixed-point position writes at +24 and +28.

The 76-byte rule row supplies the word at +10 for the unit's
16.16 value at +16 and word at +20. Flags one and two halve
the former. Flag three sets the pair to 0x2000 and one.
Campaign type 20 uses four times the base for the local team
and signed half for the other tested team. At 0x42557f side one
changes +148 from 2 to 39 and computes +150 by adding separately
truncated halves and quarters. Flag four overrides the variant
value at +0x688. The 32 words at +0x68c clear in either case.

At 0x425677 a positive AI timer halves the signed cost toward
zero before subtraction. 0x425696 writes slot plus one to the
occupancy byte. A team argument of 92 in the one-player fixture
links as team two then restores 92 on the unit. The 0x9d49a0
counts use the fourth array cleared at 0x40f5d2. The destination
test at 0x425705 includes the high building index. It excludes
the right and bottom rectangle edges. A hit sets +70 to the
building index and +98 to two. A miss offsets the target using
the installed word arrays at 0x4b0c00 and 0x4b0c50. Both
destination dwords reset to -1 before the successful return.

### Team member links

Verified at 0x467bd0 (432 FPO bytes, 12 argument bytes).
0x42520e passes a team, -1 and the unit index. Other callers
include 0x423214, 0x442a1b and 0x443515. 0x467c1f rejects teams
outside 1 through 0x834f88. Building type 6 also returns before
popping 0x665680. The popped 100-byte node links at +0 to the
previous combined head and at +4 to the previous head of its
kind. +12 holds a guest address and +16 the corresponding index.
The team rows at 0x5bbd40 have 32-byte stride. Head offsets
are +8, +12 and +16 for combined, building and unit lists.
Counts at +0, +2 and +4 increment as words. The node value at
+18 comes from a building word at 0x4c4440 or the low word of
a unit dword at 0x4c4390. A building link writes 200 at 0x8750d0
indexed by 0x5bcd74, even when the inserted team differs.

The pool-empty path calls
0x49d7d0 (18 FPO bytes, four argument bytes), inferred CRT exit
from its call to 0x49d830 with two zero flags and the cleanup
and termination path through GetCurrentProcess and TerminateProcess
at IAT slots 0xac449c and 0xac4540. The empty-pool exit remains unverified.

## Building slot reservation

Verified by eight direct calls in `check-startup`. 0x420180 has
an EBP frame and no FPO entry. The two direct callers at 0x422390
and 0x42240a pass one sign-extended team number and pop four bytes.
0x420193 divides 800 by signed word 0x834f88. Team n starts at
(n−1) times this quotient. If word 0x803c40 is one, 0x4201af
replaces the start with zero and the size with 798. The strict
comparison at 0x4201fc leaves the last slot unused. A candidate
at 0x805df0 + 224 times index needs zero dwords at +0 and +12.
0x42020f sets word 0x83a402 to 798 and 0x42022c stores signed
word 0x803c48 plus ten as a dword at +12. AX returns the slot
or -1 on exhaustion, which leaves 0x83a402 unchanged.

Run `ctest --test-dir build -R check-startup --output-on-failure`.
After unit checks, `checks/building_cases.inc` resets 800 records
and compares all bytes, AX and 0x83a402 on each reservation.
With one player and only the high halves of the two occupancy
fields set in slots 0 and 1, the first slot is 2. Reading +12 as
a word incorrectly returns 1. With 0 through 796 occupied,
including 797 incorrectly gives low byte 29 instead of 255.
The three-team cases distinguish slots 530, 531 and 532 and
exercise signed addition with 32767.

## Immediate building creation

Verified by `check-startup` for 0x4adb30 equal to one and
0x6e5a60, 0x71667c and 0x83e4d0 zero. 0x421d40 uses an EBP frame
without an FPO entry. The caller pops four dwords. Type, team, X
and Y are signed words. Types above 22 return -1. At 0x421df4
the startup flag skips the terrain checks. At 0x422323 a signed
count at 0x85e7d0 at or above 800 divided by the team count
rejects the request. Local rejection sets 0x773408, copies the
0x4b811c string with strncpy length 500, writes 150 to 0x805a54
and 0x4b5b3c, writes 15 to 0x4b5b40 and clears 0x79fde4.

0x422390 reserves a slot. 0x4224e3 reloads width and height from
the side words at +0 and +4 in the 516-byte rule. A 6 on the
first tile of the next row extends height by one for player
teams. The tile matrix starts at +56, with 200 bytes per side
and 20 per row. 0x4225c5 detects old MAPT words 3000 through
3064 before testing for a transparent -1. For other tiles the
routine writes MAPT, MAPL and owner 0x8464f0. Types 3 and 6 use
land codes 5 and 4. Entrance tiles 6–8, rows below the first for
type 12 and the penultimate row of type 8 become land 1 with
owner zero. Except for type 14, 0x4226a4 also writes the team
to 0x78bdd0 using the signed high word of 0x77b770 times 128
plus the low twelve bits.

On an old tile match, 0x42278e scans 200 rectangles. Touching
edges count. For each match, replace remaining 3000–3064 words
using 0x4b5b98 indexed by the sum of the two relative coordinates
modulo four. Write 9999 to X at 0x9098b0 and repeat. Except for
type 1, clear 0x753410. Call 0x41e900 at (X−3,Y−1) with width
plus six and extended height plus three.

0x4228fa excludes types 1, 3, 6 and 14 from 0x85e7d0. Type 10
also increments 0x77b490. Increment the word at 0x853050 indexed
by team times 40 plus type and sign-extend it into record +20.
0x432fe8 saves 640 bytes, including the final two team rows.
Record +36 uses the original rule height. The write at +40 is
only a word. Flag 0x4adb30 forces +108 to one while +112 retains
the duration, quartered for positive 0x7533e0 or 0x9d5a70.
Only the former halves the signed cost deducted at 0x423024.
Bases set the team bounds and center. Other counted types except
10 and 22 expand the bounds. 0x422ff5 advances the three-bit
cycle except for type 1.

For local structures, 0x4230a8 uses scale 0x6cc850 and an 11×11
mask at 0x4baf28. Type 6 selects mask 8, type 14 selects 4 and
the rest select 16. Redraw flags cover the square excluding row
and column zero. Mask hits write 3 at 0x66da10 and word 255 at
0x672d80, then copy 0x6e0e80 to 0x85a760 using the low twelve
bits times 128 plus the signed high word. 0x423214 links the
building if a pool head exists. AX returns the slot at 0x42322f.

## Team 99 in G mission 4

Verified on four ft_ calls. 0x424c72 skips the cap and 0x4250f8
skips team counts and serial assignment. 0x4251d4 still reads
0x6df140 + 2 × 99, aliasing word +86 of the message at 0x6df1b0.
0x42565c skips payment. The unit retains owner 99 and writes its
occupancy byte. Flags equal to two append its slot at 0x835040.

## AI starting vehicles and final balances

Verified through RET at 0x404d3a, inside 0x403350. The loop at
0x404912 visits each AI number n starting at one. It skips placement
when player count exceeds one unless 0x92ab5c equals two. 0x404972
reads PAStart with a 23-zero default. Variant two overwrites the
buffer with 44 bytes at 0x4ae5fc. ESP+0x18 and +0x1a retain the
last placement coordinates. Each recognized layout entry writes
these before duplicate testing, even the unit prefixes. M sections
use the last player's shuffled coordinates.

Use the draws at ESP+0x28 and +0xe4 as a and b. Initialize X to
the retained X plus 4(a+n)+15 and Y to the retained Y plus
7(b+n)+13. At 0x404a00 each repetition i of a type adds a+i
to X and a+n to Y. The coordinates wrap at 64. Test (X+15,Y+14)
for zero occupancy and land 1 at the center and each cardinal
neighbor. A failed test advances X by two and Y by one with the
same wrapping. 0x404aa0 creates the unmodified type for team
players+n at the center of the selected tile with zero cost.

0x404b10 reads StartCash again with default 25000. More than one
player or mode one applies selector 0x9d5ae4 (15000, 30000, 50000,
75000) and clears the building call count. Variant two forces
zero. All eight balances receive this amount. Above the player
count, 0x404c24 adds AIXtraCash for campaign play, subtracts
2000 per bt_ call and floors the signed result at 9000. This
affects unused rows through seven as well. In multiplayer, selector
0x9d6b64 values 0, 1 and 2 replace the two difficulty words with
10, 6 and 3. Divide the last balance by 1, 2 or 4, truncate toward
zero and floor at 8000. Copy to each AI row with 2 minus the
selector at 0x835260. 0x404d0f restores the variant and initializes
dwords 0x8046e8, 0x8046f0 and 0x85e76c to 0, 5000 and 15000.

## Startup radar

Verified for new missions with `check-loading` and `check-startup`.
After 0x403350 returns, 0x416915 calls the empty 0x40c310.
Unless 0x5474a0 equals three, clear the terrain variant word at
0x66cd60. A save slot other than -1 reaches 0x433a60, verified in `check-slot-startup`.
0x416965 appends DrawRadarMap() to the circular log using strncpy
with a limit of 256. 0x41697f calls 0x46e387, an EBP routine
without an FPO row. It returns at 0x46e87d. Other callers at
0x4381aa, 0x438b4e, 0x438b8f and 0x438be7 remain untested.

The first pass walks Y outside X and reads packed source coordinates
from 0x7633a0 at index 128X+Y. MAPL zero gives color 182 and
object zero. Otherwise copy MAPO to 0x7fbe50 and start with
the terrain word from 0x4c45e0. MAPT 2121–2130 on terrains
0 and 2 uses the bottom two tile bits plus 32 or 37 respectively.
0x46e4fc compares the current tile as signed against 3654.
The positive X and Y neighbors use unsigned comparisons. If all
three pass and neither coordinate is 127, use 0x4c4600.
Land 64 overrides this with 0x4c45f0.

The running word starts at MAPT address 0x774894. For colors
equal to the initial terrain word, add its low bit on terrain 2
or three minus its low two bits otherwise. Store the low byte
at 0x7f7e30. 0x46e666–0x46e676 add the tile XOR (color minus
(X XOR Y)) to the running word. This consumes no RNG draw.

The second pass walks X outside Y from 1 through 126 and edits
the grid in place. For color 182, a byte above 190 at offset
+128, +1 or +129 selects 0x4c4600. Offsets −128, −1 and −129
select 0x4c4610 and take precedence. Clear 0x668cce. After RET,
0x416984 checks for variant two at 0x83e4d0 and copies the
16384 bytes at 0x6e0e80 into 0x85a760 in that case.

## Startup input and return

Verified for the two scripted new missions in check-loading.
At 0x416a03 the signed player count at 0x803c40 and mode
0x719fa4 select the local row. At most one player with mode
other than one sets both 0x668ccc and 0x75ba10 to one. The
other branch writes -1 to 0x4af6c4. A zero count overrides
0x668ccc with 999. With 0x90a280 equal to one, 0x416a80
clears 0x4d8574, clears the back buffer, waits, flips, waits,
clears and flips again.

At 0x416ac0 each iteration saves left, X and Y in 0x754fa0,
0x7733a4 and 0x7733ac. The four zero-argument FPO routines
0x406000, 0x406140, 0x406280 and 0x4062e0 sample X, Y, left
and right in order. Each six-poll batch repeats while 0x507364
equals one. Right also pumps two single polls before its batch.
The axes clamp signed words to 639 and 479 with lower bound
zero. When 0xaa2244 is zero subtract the signed origin words
at 0xa133c4 first and leave raw coordinates intact. The alternate
0x5474a8 == 1 path (two single polls per axis, raw return)
is inferred from 0x406021 and the corresponding Y branch.

The twelve 256-word arrays in store order hold screen state
(0x6ccb00), X/Y (0x762f70, 0x763170), rising left edge
(0x66d420), held buttons (0x75ed50, 0x8040d0), view coordinates
(0x6cdf20, 0x6ccd00), two bitwise key unions (0x78bb70,
0x6e73c0), 0xffff (0x852910) and one (0x803c60).

At 0x416c0f reset the counters, read local time into 0xa134e0,
clear 100 dwords at 0x6cc940, copy the local row to 0x75ba10
and clear 20 words at 0x6682e0. The IDIV at 0x416cc4 stores
signed 0x8046f0 divided by three at 0x8046e8. For slot -1,
0x416cf1 appends the completion log via CRT strncpy, clears
0x4aede8 and returns AX zero. The calls at 0x416a40 and
0x416ce9 remain unverified and surface their callee addresses.

### Multiplayer music selection

Verified at the caller with a supplied synchronization result.
At 0x413565 the original stores the return from 0x40c320 in
EBP-0x20. The host path at 0x40c376 masks CRT rand to seven
bits. The timeout return at 0x40c488 is -1. With signed player
count greater than one, 0x413675 masks the dword to four bits
and indexes the same 0x4aa228 table as campaign music. Entry
15 is five. Thus a timeout selects BGM5 before the terrain
override. The tests at 0x413686–0x41369c replace 0, 11, 13, 15
or 16 with one. This fallback is inferred from the instructions
because the installed table contains none of those values.
CRT sprintf at 0x49c430 formats the track at 0x4136b5.
Terrain 3 overwrites only the filename with BGM18 and leaves
the selected track in EBP-0x20. The network exchange itself
is outside the comparison.

## waveOut format fallback

Verified for the waveOut branch of 0x486a1f with the 250 ms
latency pushed by 0x46f601. This linked audio routine has no
separate FPO entry. The caller 0x46f5d0 has 80 bytes and two
dword arguments. It closes the previous device at 0x486eda,
calls 0x4893b0 with the rate and passes the mode, window and
latency to device setup.

0x486a88 halves the candidate sample and byte rates together.
0x486aa7 keeps the initial selected sample rate at 0x549320.
The comparison at 0x486aaf uses 11025 samples per second to
decide when to change format. For a 44000 request and mode 3,
the query order is as follows.

| Channels | Bits | Rates in order | Bytes per frame |
| --- | --- | --- | --- |
| Stereo | 16 | 44100, 22050, 11025 | 4 |
| Stereo | 8 | 44100, 22050, 11025 | 2 |
| Mono | 16 | 44100, 22050, 11025 | 2 |
| Mono | 8 | 44100, 22050, 11025 | 1 |

0x486ae3 and 0x486af1 skip 16-bit and stereo candidates when
the corresponding request bits are clear. Each query calls
waveOutOpen with flags 9 at 0x486b0c. On rejection 0x486b26
tests **bytes per second** against 11025. Exhaustion returns
15. After a successful query the CRT copy at 0x49e6c0 stores
the 18-byte descriptor at 0xa57480. At 0x486d81 flags zero
request the actual open. Failure here returns 12 immediately.

0x486d9d chooses 0x80 silence for byte samples and zero for
words. 0x486e09 commits the accepted rate. 0x486e19–0x486e42
retains the interpolation bit, sets bit zero for stereo and
sets bit 7 for bytes or bit 1 for words. At 0x4895f1 stereo
can select MMX, while mono retains the scalar mixer. The timer
at 0x4864f7 aligns positions using the accepted stride at
0xa5748c. SDL takes the same PCM format as its stream input.

A request of 4000 and mode 3 succeeds on the first scripted
query with 2756 Hz and 11025 bytes per second. Halving each
field independently accounts for the extra byte. The repeat
call to 0x4893b0 rejects 2756 and retains the tick length from
the original request. Native device availability, DirectSound
and timer jitter remain unknown. For a retry sequence reaching
a zero sample rate, the port reports 0x486aaf.

## DirectSound selection and timer

Verified against the linked audio library with scripted device calls.
The setup entry 0x486a1f lacks an FPO row. Shutdown 0x486eda has a
155-byte FPO range and no stack arguments.

* After the successful waveOut query at 0x486b0c the CRT copy at
  0x49e6c0 supplies the format at 0xa57480. At 0x486b49 a window and
  the factory at 0xa57494 enable creation, cooperative level 2
  (0x486b7d) and a 96-byte caps query. Bit 0x20 at offset 4 rejects
  emulation. The code tests the bit without checking the query result.
* CRT memset 0x49e810 clears the 20-byte descriptors. The primary
  (flags 1, no format, 0xa57470) gets the selected format at 0x486c05.
  The secondary (flags 0x8000, 0xa57460) requests one second of bytes
  at 0x486c64. Its reported size at 0xa574a8 determines the ring size
  and the remainder at 0x486d03 for latency. Looping playback starts
  at 0x486c91 before format commitment and mixer setup (0x486cde).
  Success selects timer 0x486294 and driver 0x4c7120.
* Failure releases acquired interfaces in reverse order at
  0x486d46–0x486d67 and opens waveOut at 0x486d6d without repeating
  the query. A committed format survives mixer failure. The mixer
  returns 5 for zero channels and 7 above 64 (0x4895d3, 0x4895dd).
  The waveOut caller saves 5 at 0x486e20, resets and closes at
  0x486ebb and 0x486ec7, then returns 5 at 0x486ed3 in both cases.
* The timer rejects reentry, locks the whole buffer at 0x4862db and
  handles 0x88780096 by restoring, restarting looping playback and
  retrying once at 0x486313. Failed locks leave cursors unchanged.
  At 0x48632e the aligned play position determines the music endpoint.
  The aligned write position plus latency modulo the granted size
  determines the effects endpoint. Mixing and copying run music first,
  then effects, tail before head across a wrap. Unlock is at 0x4864e7.
  After timer cancellation 0x486f0c stops the secondary before reverse
  release. The driver pointer clears at 0x486f6b.

Native device availability and callback timing remain unknown.

## Selection frames and labels

Verified in `check-mission-step` S80–85. The caller at 0x431040 and
0x430e90 have no FPO records. The latter takes six dwords and the caller
pops 24 bytes. The four sprite commands use 0x834f8c with frame numbers
0 through 3. The right pair starts 12 pixels left of the right edge and
the bottom pair five above the bottom.

At 0x430e90 the origin of the bar is (left + 10, bottom − 3), with
width right − left − 25. Four boxes go to 0x4935e0 before the low
32 bits of the product at 0x430f2f are divided by the maximum at
0x430f34. The signed quotient goes to three more boxes unchanged.
Above two thirds the colours are 6/0x35, below one third 12/0x10,
and otherwise 10/0x36. S80 exercises the owner change from team 99
to the local side. S81 repeats the group selection path. The type
0/1 payload label uses 0x4b8220 and a positive word at unit +0xc4.

For buildings, 0x431e7c–0x4321df subtracts the camera in tiles,
then applies the pixel offsets. The text at 0x4dc498 is the name
for the owner or row 291 with that name for an enemy. A positive
word at 0x4c1db8 replaces two bytes with a hyphen and a terminator.
The visible name origin at building +0xb8/+0xbc is cached even
for width two, where there is no text draw. Wider buildings mark
5 × 2 cells for redraw. A repair (+0x5c) formats row 292 into
the same buffer and has its own clipping test and 3 × 2 redraw.

## Transport and troop draw callbacks

Verified by [check-unit-draw](qemu-probe.md#unit-draw-comparison) and
S86–88. Both callbacks take one index. Their RETs at 0x427196 and
0x4291da delimit routines without FPO rows. Coordinates are signed
words before adding pixel offsets. Visibility sets +0x65c and a hit
rectangle at +0x65e..+0x664. A second call to 0x426600 can reduce
the hit rectangle Y a second time.

* 0x426f30 uses unit +0x34 shifted right 17. Type 1 adds 8 and
  queues the truck at (−42,−28). Type 0 adds 12 and uses height
  (+0x38 >> 13) + 1. Orders 13 and 14 prepend a sprite from 0x71b320.
  For detail above 1, 0x4938d0 (FPO 80/20) emits command 1 with the
  carrier at (−25,−16), ignoring its fifth parameter. 0x4949c0
  (FPO 16/20) is a RET. The final carrier uses the raised origin.
* 0x428f70 calls 0x493790 with 0x8574f0 then 0x426600 with
  0x85304c or 0x83a4b8. The pose at +0x656 distinguishes −1 and
  99, both with 32 directions, and only −1 uses +0x670 to advance
  one frame. Other poses below 900 use 12 frames per octant from
  184, 900 through 914 use 15 from zero and larger values update
  the hit rectangle alone. See [G11](live-loop-plan.md) for the
  observed caller and frame sequence.

### Unit draw table

Verified by [13,410 original calls](qemu-probe.md#unit-draw-comparison).
Index the 76-byte rows at 0x4c0858 by unit type. Row +0x40 supplies
unit +0xcc, called with a single slot at 0x4313fa. The two empty
callbacks 0x426f20 and 0x4287f0 have FPO entries with four argument
bytes. The other bounds follow from the table entries, jumps and RETs.

* 0x427400, 0x427560, 0x4276d0, 0x4282b0, 0x428530 and 0x428690
  queue hull then turret. Types 3 and 9 subtract five from the half
  angle for the hull. The turret offsets use the hull angle with bit
  zero cleared, at 0x9e5000 and 0x9e3c00 plus 64 × type. 0x428410
  forwards to 0x4271a0. 0x428430 draws only the gun, 0x428140 the
  mobile base. Its second side shifts the bitmap ten pixels right
  without moving the left selection edge.
* 0x427b30 clips after its side-specific adjustment, emits a banner at
  +0x680 on poses below 900, and treats +0x656 as a signed word.
  0x428800 sets dword 0x4dea60[slot] on flash +0x670 ≥ 14. With the
  latch set, flashes below five and pose 99 on order 3 reuse frame
  245 plus 15 × direction. 0x428a60 moves the priest rectangle (−6,16)
  after clipping. 0x428c70 selects by the owner's 0x6df140 entry.
  0x4291e0 uses 15 frames per octant above 899. 0x4293d0 omits the
  power-up sprite of 0x426f30.
* 0x427870, 0x427e70, 0x429700 and 0x429980 read the walking pose at
  +0x656. The 20-frame leg banks use signed head offsets at 0x4b5e20,
  0x4b5e58, 0x4b5e80 and 0x4b5ea8. Pose −1 reads the preceding word.
  0x429c04 advances the rocket bank by 32 only above cooldown 30.
  The armed spider at 0x4299af skips the viewport origin on its hit
  rectangle, legs and turret. The unarmed 0x429870 adds it.
  These checks compare queued commands. Framebuffer coverage depends
  on which units the continuous missions actually show.

### Live mission display

Verified by `check-live-loop` on the [G11 setup](live-loop-plan.md).
`MissionRuntime` keeps the object arrays, call stacks, three draw queues,
graphics memory and all three random streams alive from 0x4515e9.
0x40e820 advances the opening and closing WS1 movies on 50 ms boundaries.
For a character the delay uses the cursor clock, two 16 ms waits when
starting at zero. Each left-button read polls even on empty input.
0x40f282 releases briefing graphics through 0x408070. A separate block
is subtracted twice from the total, and only a last slot pops. G11
retains NEWFONT.COL and empty slots 0 and 2. The allocation table has
155 entries and reports 8,308,202 bytes on the silent path.

The previous step's EBP−4 is read at 0x417d05 when the last key was −5.
With empty polls the call at 0x41d1e0 left return address 0x41d1e5
there. The guest switches stacks before saving registers to avoid
clobbering this operand. The port carries it as a value across iterations.
The idle player call at 0x418c2f enters 0x45f3a0, 0x465540 and 0x460680
before the zero remap at 0x4930d0. Active actions can take other paths.

0x457610 reaches the type 20 ground update through 0x456e80 and 0x454d20.
0x454690 checks occupancy and hazards before the destination and idle
dispatch. The search after +0xaa exceeds 130 + 4 × (index & 15) uses
0x455506 and the four traces at 0x454c20. Turns advance in half steps
with mask 0x3ff000. The rating lookup at 0x46850f takes the full signed
owner. The indoor owner 92 reads 0x9d5be0 in the adjacent palette,
so masking the owner changes the following AI state.

The first submission displays the cursor over the earlier surface.
0x496140 consumes a completed queue on its next submission. 0x4967e0
selects the BIM frame and the word at +28 for each of 20 × 13 cells.
0x496950 reads four column-major light values and advances a 12-bit
fraction per pixel pair. 0x498960 dithers on alternating pixels.
Sprites use the RGB565 shift and mask blends, shadow mask 0x7bef
and right-edge clipping at 0x499c50. The cursor at 0x49a130 saves
the covered pixels. Ordinary submission passes zero at 0x493f88.

0x495f00 reads the dword preceding the particle array at 0x54c680
during the backwards scan, overlapping offset 760 of the final palette
variant. Even with no live particles the clock advances and the wind
update consumes two CRT draws. `source/core/x87.hpp` keeps a 64-bit
significand through the finite operations and rounds at the binary32
store. Losing precision early changes the velocity at iteration 79.

## Live saves and restores

Verified by `check-save` and `check-slot-startup`. See the
[ordered fields, filenames, file codec and repair offsets](save-format.md).
0x4321f0 and 0x433a60 copy 310 spans. 0x4748e0 and 0x474a10 use the
dictionary at 0x5acd20, initially all spaces. `SaveGame` keeps the untouched
tails and opaque fields in little-endian storage and transfers the active
fields to and from `MissionRuntime` in `save_state.cpp`. The main table
cursor 0x90a27c is serialized. The effects cursor 0x9d49c0 and CRT state
are outside the save. At 0x40f4b2 the restored side and mission select
the map. The same slot is loaded at 0x40ff65, 0x416941, 0x416ce9 and
0x41cf21. Only then does 0x41cf29 clear 0x835034.

Iteration 81 after loading the G11 field-test slot reaches the order check
at 0x421e65 with no headquarters. MOVSX reads −1 from 0x716d70[team].
The multiply by 224 and CMP at 0x421e77 read a dword from 0x805d10.
This aliases overlay X words 344 and 345 at 0x805a60. In the live run
both words are zero.
S89 and S90 in `check-mission-step` set the words to (2, 0) and (2, 1)
for team 2. Only (2, 0) produces a building, confirming the dword comparison.

## Front menu

Verified by [check-front-menu](qemu-probe.md#front-menu-comparison). The
frame-pointer routine 0x40d910 resets 0x5474b4 before drawing five buttons.
Escape and Enter override a mouse selection in that order. The four
scan words at 0x71b428, 0x71b40e, 0x71b43e and 0x71b404 select JIVE
and reload the labels at 0x450cb0. The apostrophe in row 252 has glyph
0x0b1c. The signed word index at 0x4941f0 reads 0x4d9a30 (zero) while
0x4942aa uses the low byte and offsets the drawing by eleven rows.

0x40d3a0 leaves the back surface locked after 0x476aa0 and draws both
crests before presenting it. The press bounds are inclusive at X 103–217
and 423–537 and Y 183–297. Five more updates draw 0, 1, 2, 1, 0 on the
selected side. 0x40d448 leaves the first crest palette at 0x9d5af0.
0x40d7f0 rechecks the installed animation. Scan 25 continues past the
prompt. Escape returns to the menu. 0x40dc2b invokes the load dialog.

0x40dce0 (1,264 FPO bytes) initializes the two type 7 selectors and
two sliders. The rate normalizes to 11000, 22050 or 44000. The live
level bytes are 0x5492cf and 0x5492d2. Their saved words are 0x507368
and 0x54749c. Confirming invokes 0x451790 (576 FPO bytes) and 0x46f5d0.

## Opening and exit

Verified with the [startup comparison](qemu-probe.md#startup-through-the-main-menu).
0x451135 and 0x45114d bracket 0x497270 on DATA\\opnauto.bmp. Two further
flips bracket 0x478d30. 0x40e480(999,0) leaves the back buffer intact
and resets Escape on return. 0x40ccd0 clears twice around one 16 ms wait
and never presents a title picture. 0x4513b6 consumes one CRT value,
masked by seven. 0x4514ab waits 500 ms, 0x4514c7 calls 0x40d910 and
0x451575 waits 3000 ms after the fade request. At 0x4516fe the exit
branch writes options and waits for button release. 0x451725 loads
credits05.bmp. The loop from 0x451732 checks the button, Escape and
the 250-wait cap, in order.

Verified under waveOut. 0x46f5d0 (80 FPO bytes, eight argument bytes)
calls 0x486eda, 0x4893b0 and 0x486a1f. 0x489623 clears 0x54931b.
0x4895a9 rebuilds format tables, tick duration and buffers. The current
voices, player state, ramp bytes, 0x54932c ticks and 0x549324 remaining
samples survive the switch. Resetting the last field changes timer one.

### Unit removal

Verified from 0x42d420, 0x4210c0 and 0x4678d0. With 0x71667c set
the sender clears unit +0xc and queues command 11 for the responsible
player. The receiver calls 0x42d420 on the still populated unit. Armour
at 0x4c0858 + 76 × type + 0x1c selects the explosion and metal pieces.
0x42da42 reads the original side word before normalization. Team 99
therefore reads +0x56 of the message buffer at 0x6df1b0. 0x42dc51
adds 48 to the local alarm or the owner's row at 0x719fb0.

* 0x4211bc removes by swapping with the tail. Only the selection
  and twelve player groups clear their vacated words. Team and
  subgroup members at 0x77b4e0 and 0x6dd2f0 retain the old tail.
* At 0x4678d0 a node leaves both linked lists at +0 and +4. Its
  +0 becomes the old free head at 0x665680. A computer follower
  with action 4 can match by pointer or id and receive order 7.
* 0x421504 scans all 16,384 reservation words. The cleared unit
  retains only its reuse time at +8 and the high index becomes 178.
  0x42dc97 can replace it in mode 2 (0x83e4d0). Starting health for
  type 20 at 0x42535c depends independently on 0x719fa4.

### Fragments and fire

Verified at 0x45c380 and 0x45c980. Both postpone flight by slot index,
take a divisor even when it is zero, apply drag per tick and process
a bounce only after the tick loop. Metal slows to three times the
truncated quarter speed. Unit parts halve their speed. The first split
can allocate two new objects which run later in the same pass.
0x42e870 draws at ground height at detail above two, then at
(+0x5c >> 13) + 1 pixels higher. 0x45eea0 tests the integer step
against terrain, switches the burning figure to its terminal animation
and counts down only after frame 13. 0x4301a0 increments 0x4b652c even
when the figure is clipped.

Command 99 uses span 0x499965. 0x4977db builds sixteen RGB565 colours
from the 8-bit triples at 0x4d8aa0. Each pixel's upper nibble becomes
the level and the lower nibble selects the colour. 0x4999d8 uses the
first level for both words, enters even with zero pairs, and drops an
odd tail after at least one full pair.

## Ground fire and retreat

Verified against the installed PE by `check-weapon`, `check-shots`,
`check-projectile`, `check-ray` and the campaign starts.

* 0x455f6b checks concealment and +0x688 flags. Bit 3 creates type 29,
  clears the order and formats row 38. Otherwise it stores the two
  cells, stops motion, releases +0xd6 and checks both targets. After
  0x43efb0 the range check uses one and a half times +0x92. A state-9
  unit at or below half of +0x74 heads back to +0x6a/+0x6c. Inside
  range it temporarily changes order, invokes 0x43c0c0, restores +0x64
  and returns to order 3. Outside it sends the move and state 6.
* 0x43c140 tests +0x642 for the first step. Later calls turn the hull
  and turret in separate loops, then move toward the centre in up to
  two passes. 0x43cbac tries up to 24 directions. The last twenty
  positions are paired at +0x5ee/+0x616 with cursor +0x63e. 0x43d000
  tries both sides with shared depth 0x4dd300. Equal distances at
  0x43d417 give −1. 0x43cfd1 can enqueue an attack on a wall.
* 0x43efb0 updates a target's +0x66e. At frame multiples of 16, ready
  weapons other than 2, 18 and 34 draw two main table values for
  +0x4c/+0x4e. Reaching the desired heading while turning still costs
  one invocation. Bit 0x400 snaps to the desired heading. Type 37 uses
  the close-range override at distance below 180 and reload below 30.
* 0x43e280 computes the muzzle with the six DATA offset tables. The
  delayed shot of units 33, 34 and 36 skips the hull offset at 0x43e499.
  Their next shot includes it at 0x43e674. In B2 this changed unit 5's
  muzzle by one pixel at iteration 434. Type 8 adds the middle muzzle
  before dropping the fractional bits. Type 17 can create twenty
  type-42 shots delayed by four ticks apiece. 0x43f5cb changes sample
  selection with 0x4afbe8 but charges cooldown against the original ID.
* 0x45bd30 calls 0x495530 once per tick. The tail uses signed tenths
  of velocity. The last hit remains visible for one draw at 0x4956b0.
  0x45bf90 handles shell trails and 0x495970 builds the muzzle flash.
  0x45bd70 can recheck a released slot. 0x42b9fc and 0x42ba6f read its
  current kind after impact allocation. 0x45be60 expands a spiral and
  restores its owner. 0x45d930 checks indoor collisions after advancing.
* 0x42c95b indexes 0x9d6340 by the shooter's team. Team 92 in G4 at
  iteration 277 reads 0x9d64b0 in the command state. The cash addition
  at 0x42cc6c writes the dword at 0x834b70, two words of 0x834a80.
* 0x493400 queues the endpoints. 0x497880 sends X above 4000 to
  0x49bfd0 before clipping the original line. The clip passes update
  both positions and intensities using extended precision. 0x49bd10
  blends one pixel per step and skips the last endpoint.

## Demolition and team exit

Verified by [check-demolition](qemu-probe.md#demolition-comparison) and
[check-mission-step](qemu-probe.md#mission-end-comparison).

* 0x4585e7 enters 0x42ccc0. With 0x71667c set the owner sends type 11,
  building index and −1, leaving the row for the receiver at 0x445c3f.
  Direct destruction first calls 0x4207a0. Type 6 inspects the four
  neighbouring wall cells. 0x420ba2 walks the side-specific 10-wide
  footprint, updates the tile, light and occupancy grids and marks each
  row for redraw. The bottom apron and the first free slot among 200
  wrecks at 0x9098b0 depend on the footprint and terrain.
* 0x420240 replaces 0x852b20, updates team counts, announces HQ and
  last-building losses (GameText 279 and 280), unlinks 0x4678d0, and
  dims the rectangle again including mask holes. It clears the record,
  puts 0x803c48 + 10 in +0xc and writes 798 to 0x83a402.
* Only the type 11 effect uses the saved kind. Reads of the cleared
  building at 0x42cf5f, 0x42cfc4 and 0x42d05d explain why walls also
  make effect 32, sound 61 is requested twice, and the 95-point alert
  reaches team zero. The delay at effect +0x40 counts down at 0x45ed70
  before the animation advances. 0x42f450 draws bank 0x804060 at
  (x−48, y−184) and reuses the adjusted coordinates for invalidation.
* 0x445dd8 dispatches type 99. Action 1 leaves with code 321. Actions
  2 and 3 destroy active units then buildings, reloading the high index
  after each row. Both team totals are cleared. Action 3 starts the
  quit counter at 0x9d6310, posts the first notice for 800 + twice its
  length, and tests the third command word before leaving. 0x445fff
  clips a received text message to 50 bytes and its report to 45.

### Local player controls

Verified in `player_controls.cpp` by [local player inputs and the G1 replay](qemu-probe.md#local-player-comparison).

* 0x418c2f calls 0x45f3a0 after the building panel. 0x834f90 selects
  the handler. 0x858514 is the primary index and 0x78bd70 identifies
  the unit, with 0x66d418 for a building. 0x6dd208 counts words at
  0x6df160. 0x8564e0 suppresses drawing and many local side effects.
* 0x460680 records the press in world pixels at 0x4c1dd4 and 0x4c1dd8.
  Four pixels on either axis turn the release into a drag. The drawing
  pass marks the rectangle edges. 0x460c18 saves the old selection on
  the stack. On a Shift release 0x460f10 can read one of the
  [earlier stack writes](#selection-backups-by-caller).
  A right release calls 0x4673c0.
* 0x460680 recalls from 40-word rows at 0x66cdd0, counts at 0x67fde0.
  A source word of −1 advances the output index without a write.
  0x462e1f skips this slot during selected-unit recall. Control stores
  only active friendly members. 0x462af9 reads eight names at 0x4c1ed0,
  required ranks at +160 and power costs at +176. 0x45f455 changes
  the weapon, range and delay of each selected indoor unit.
* 0x464ee0 picks the cursor and 0x463550 saves a screen position at
  0x4e0d5c and 0x4e1578. While the button is held, the highlight uses
  the old 0x4e12d4 before the mouse chooses a row. Release uses the
  original point. A radar edge at 128 is included only on hover.
  0x463fef issues both the order and state change, preserving slots
  skipped in a group. The blocked destination path at 0x46409f passes
  the building scan's exit index to FindGoodDest. Speech selection
  changes the effects cursor even with the sound device disabled.

### Construction and deployment

Verified by the [construction comparison](qemu-probe.md#construction-comparison).
At 0x45f709 the seven panel types at 0x4aa268 use only the occupied
columns. 0x45f9a1 swaps seven selection words for the pinned building.
0x461750 checks the repair strip and R key, demolition and targeting.
The invalidation at 0x461c09 passes X for both coordinates. 0x4644c0
uses the first loaded silo and creates effect 16. The flight is separate.

0x465940 draws up to eight HQ choices with paging. 0x45fcb0 previews
the footprint using the local team rectangle, the 0x8352f0 land bytes,
tile IDs and 0x6d3920 occupancy. At 0x46034a the fog test reads
`(x+i)*128 + y+i` even for an empty cell, independently of the other
loop counter. Types 6 and 14 use the corner and radius ten, and remain
selected after release. Other restricted buildings use the centre and
radius five. 0x4604b1 calls 0x421d40, which can reject a green preview,
for example on tile 0x491. 0x41fb00 clears status even after failure.
0x493470 queues command 2, with the tile selector 21 skipped at 0x4966f5.
The marker frames are 0 and 1 in 0x77b450.

The land write at 0x4225f8 targets the grid copied from MAPL at startup.
Writing to the old layer left stale ground in the next preview. The same
live bytes feed 0x454c20 and 0x4552ad. 0x465f30 uses the build rules at
0x7ffef0. At 0x466802 the quantity strip requests 1, 2, 4 or 8, upgrade
costs apply the multiplier before the discount and the unit cap warning
does not stop a purchase. All same-type factories must be idle. The
duration halves from two factories on and has a minimum of five.
0x423250 queues order 2 followed by order 999 for a map release.
Commands 8, 9 and 10 sign-extend the received word into building +0x5c,
+0x68 and +0x68 respectively. Command 9 with zero clears +0xa4 to −1.

### Empty selection and message editing

Verified with [the drag and chat probes](qemu-probe.md#shift-drag-and-chat).
At 0x460c16 Shift skips the backup at 0x460c18. An empty result still
reads ESP+0x10 through +0x13 at 0x460f10. On the direct
0x45fc2b path this is EBP−0x280 in 0x416fe0, or ESP−0x4c at 0x418c2f. The push at 0x41df01 leaves EDI
there. Its high half initially comes from 0x00850000. 0x417b11 clears
DI. 0x418a22 loads EDI with a sort index before each comparison. 0x418a63
writes the X word of the second entry into DI. The resulting count
can exceed 40. Subsequent word reads at indices 40 through 289 alias
the bytes of the line at 0x6df1b0. Unknown adjacent addresses still stop.

0x465540 uses scan table 0x4c1d70, counter 0x834fb0 and 22 characters
plus the cursor. A held key repeats after 40 steps, then every fourth
step. The first enemy HQ selects the recipient at 0x66d418. The labels
use text rows 187 and 188. 0x49da30 lowercases the command and compares
the first eight characters with vscandle. That prefix reveals the map
without sending an order. Other submissions set 0x716d64 to one and
copy to 0x834a20, even when empty. Nonempty lines queue order 101.

### Mission return and repeated initialization

Verified in [mission transitions](qemu-probe.md#mission-transitions).
After the last 0x492c00, 0x41d217 clears the pointer bank and frame,
writes 0x75ed40 and 0x4aede8, samples the ticks and epoch, and stops the
current music. The six calls to 0x494060 each update the cursor. They
publish only five times here. 0x493f20 tests 0x4d7dc0, which was cleared
at 0x49404b after the last submission. The first call rebinds it.
An already locked surface gives six visible copies.

0x408110 releases the graphics and resets the arena. The win path at
0x41d3bb requires one player, 0x9e2d84 equal to one, and mode zero.
0x41d3f8 reads Map from Missions.ini using the campaign side 0x5474b4.
The local team word at 0x6df140 + 2 × 0x668ccc selects the movie side
independently. 0x40e52a clamps the signed mission number minus two to
0..14. Four tables at 0x4b4ce8, 0x4b4f40, 0x4b5198 and 0x4b53f0
hold 15 names of 40 bytes each, in campaign order. Map 999 clears the
slot and exit flag, sets 0x4b95e8 to 321 and plays the movie, BGM17
and credit images 1 through 4. Each image waits up to 400 intervals.
Otherwise a pending slot or exit suppresses playback.

0x45165b tests exit 666 before deciding between 123 (load a mission at
0x4515fb) and the front menu at 0x451216. Exit writes settings and shows
credit 5. At 0x451637 the result goes back to 321. 0x40f2ef clears loading
progress. 0x435580 clears exactly save entries 10 through 185 except 18
(0x672d80). In particular, 0x4afa58 retains the shuffled deck. 0x446450
clears eight active dwords starting at 0x87ac90 with stride 0x10d00 and
sets every reservation word at 0x9014a0 to 0xffff. The second call at
0x40f399 repeats it. The game history, campaign cycle and unwritten bytes
in the three display queues survive. At 0x402c07 a missing Map defaults
to 999, changes DI and 0x8574f8 to one and retries. If mission one itself
is missing, the port reports the repeat at 0x402c07.

### Movie sound and display timing

Verified at 0x40e480. [Combined playback](qemu-probe.md#movie-and-soundtrack-comparison)
uses the intro selector 999 and the 15 pairs of 40-byte entries per
side. 0x40e514 selects the tables beginning at 0x4b4ce8 and 0x4b5198.
Use the table index, clamped after subtracting two from the advanced
mission number. The clip numbers in the filenames are not sequential
in those tables. After load, 0x489747 leaves the music level at 128.
Setting the configured level via 0x489d51 also writes the target if the
level differs. Starting the mixer at the configured level lost that
target byte on the very first callback. The final display remains
available during the music fade. The timer continues through the first
close delay and stops with the device.

### Battle cards

Verified in [the card comparison](qemu-probe.md#battle-card-comparison).
The two words from 0x418f58 arrive at entry +4 and +6 in 0x445c3f.
If the first is at least 900 and the second is not −1, 0x441ec0 gets
the low 12 bits of the second as target, the low 12 bits of the first
minus 900 as card and the second high nibble as player. The receiver
overwrites both words with −1, then clears the hand word at 0x75ba20
indexed by 8 × player + first high nibble. This happens even after a
re-deal or refusal. Neither removal test that follows then succeeds.

0x441ec0 uses an EBP frame. The 52 destinations are at 0x444abc.
Cards 16, 40, 41, 47 and 48 use buildings. Cards 27 and 49 skip the
target lookup and the local marker. Type 17 units increment +0x676
and stop before the effect. At 0x44213c Joker computes (old owner +
target index + (X >> 4)) modulo 52 without drawing a random number.
24 becomes 17 before the ordinary substitutions. Single-player maps
15, 17 and 18 to 4, 32 and 3. Otherwise 42 and 45 become 4 and 32.
A resulting building card becomes 4.

For 10 and 51 the signed health at unit +0x10 halves before a deduction
of 30 or 60 in 16.16. Only with 0x803c40 > 1 do live type 6 walls lose
100 at +0x54. Every fourth wall slot receives an effect. Capture at
0x442949 keeps the old team while editing targets and selection. The
report uses the old owner even if the action changed it. The new label
is effect 28 with +0x5c = 500 + resolved card. 0x444786 starts a 30-tick
radar box and lights through mask 9. The corner starts five cells from
the target even when 0x6cc850 doubles the mask width.

### Silo missiles, beams and flags

Verified at the [callback comparison](qemu-probe.md#missiles-beams-and-flags).
0x45d4b0 (1,056 FPO bytes) steps the type 16 position by +0x40 and
+0x44 before the lift test. Below 0x100000 altitude and at most 0x2000
speed the first tick adds 0x2000 to +0x5c and returns immediately. A
turn uses the doubled Y difference at 0x429c50. The descent test at
0x45d6ca uses absolute X at 0x71ba20 (slot 1) with the current Y. The
six-pixel collision uses both current coordinates. Release precedes
allocation of effect 11. The blast takes 50 from the health of active
units and buildings within 85, unless unit +0x650 or building +0xb4
is set. 0x42ecd0 draws the missile and an altitude-offset shadow.

0x45d8d0 advances the short type 17 animation. 0x42edd0 queues five
copies including two at the same lower position, then releases it even
when clipped. The bank pointer at 0x67fdc0 read zero after 120 frames
of G11, G1 and B1. The corresponding 0x858510 values were nonzero.
0x45da60 and 0x45edf0 return immediately. Type 19 releases on draw at
0x42f0c0. Type 34 starts its beam again at +0x50/+0x54 or the unit's
weapon offset on each call to 0x42f570. It uses the effects random
cursor for bends, the CRT for glows and the 0x5474a4 setting for
alternating pixels. A hit can free and reactivate this slot during
drawing. The tail advances +0x64 and suppresses further checks via
+0x70. The shooter gets a third of the table lifetime at +0x96.

0x45f080 (800 FPO bytes) tests tiles 0x491, 0x492, 0x49b and 0x49c.
If the low nibble at 0x8464f0 differs from the flag team, it writes
+1 or −1 at 0x9e2d84, clears matching unit +0xc2 words and snaps to the
shared corner. Otherwise it scans for a carrier or the first unit with
both differences below 20. 0x430340 uses 0x839310 indexed by team.

### Carriers and pickups

Verified in [the callback comparisons](qemu-probe.md#carriers-and-pickups).
The table at 0x454654 dispatches unit orders in 0x452f30 (5,984 FPO
bytes, types 0 and 1). The refinery search at 0x452fdb and 0x453e54
uses 0x8351d0. Another unit on the same team of type 0 or 1 reserving
that index at +0x46 excludes a refinery even if inactive. The building
must have +0x68 other than 1 and zero +0x6c. Stock at +0xa0 plus the
signed load from building rule 3 +0x1e cannot exceed rule 4 +0x1e.
0x453673 instead uses 0x6df3b0 to find a mine with a full load and
checks only active reservations. At 0x453264 the pad reservation test
requires that one unit be both types at once. No pad is excluded.

0x453802 and 0x454002 save the order fields at +0x62, +0x64 and
+0x46 while the truck uses +0x66 for the ground route. Inside 64 pixels
the next state docks. The wait in +0xa8 runs to 20. Extracting ore
clears +0xa0 even if the carrier already has cargo in +0xc4. At
0x4545e5 unloading clears the cargo and sets refinery +0x6c to 120.
0x457740 (816 FPO bytes, type 22) updates four passenger words at
+0xb2 before movement. Their height is lower by two raw fixed-point
units. The turn masks half-steps with 0x3ff000.

0x45da70 (4,752 FPO bytes, effect 27) releases below zero life,
advances the animation when +0x34 exceeds six, and increments +0x38
modulo four. The unit scan then steps by three. It skips nonzero
+0x3a. Visibility uses mask 9 from (x − 5, y − 5), countdown 2 and
the mask value. Card reveal uses countdown 3 and visibility 3.
0x45de4c checks 0x668ccc for sound 48 and 0x75ba10 for the notice.
Without buildings the substitutions include 0 to 14, 7 to 12 and
6 to 20. Result 9 writes 0x4b9d48. The dispatch at 0x45dfbd uses
23 entries at 0x45ec9c and messages in GameText rows 59–82.

### Ore and building updates

Verified against [the building and delivery probes](qemu-probe.md#ore-and-building-updates).
The 23 original types at 0x4bb7b8 have a 516-byte stride. The callback
at +0x40 is copied to building +0x94. The following six complete the
13 distinct nonzero update addresses.

* Temporary structures use 0x420240 to remove themselves. The mine at
  0x458a90 (176 FPO bytes) writes 0x3e6 for the local team and 0x3e5
  otherwise. The foundation at 0x459940 (160 bytes) makes its cell
  traversable and increments +0x6c once per update. After three it
  calls 0x45b1e0. This visits a 3 by 3 square including coordinate 128,
  zeroes the tile of each class 2 cell and requests a redraw.
* 0x458fc0 (1,216 bytes) checks signed +0x58 / 3 against the integer
  part of health. It checks capacity at 0x4bbde2 before attempting
  extraction on matching low two bits of 0x8351d0 and the building
  index. Offsets 0 through 3 from (x, y+1) are visited with the x
  loop outside. Both signs must fit strictly between 0 and 128. The
  order is (+,+), (−,−), (−,+). 0x4591bc tests AL again and skips
  (+,−). No ore sets raw health to −9999. Stock +0xa0 and carry
  +0xa8 advance by type × delta × 4. At 80 the carry loses 80 once,
  one MAPO byte decreases, and 0x77b770 supplies the address of its
  mirror in 0x7fbe50.
* 0x459480 (960 bytes) searches for a free truck exit on completion
  via 0x4245c0. The dock timer +0x6c subtracts 0x71b5f4 and changes to
  −182 at or below zero. Even on that tick it then advances the
  negative phase by 0x71b5f4. Drawing the dock writes 0x9d59f0 and the
  low half of 0x9d5a40. With a power deficit the low six bits of
  update number plus index must be below max(8, 45 − (deficit >> 1)).
  Even the last partial stock loses 2 × delta, floors at zero and
  credits the team 4 × delta.
* 0x45a3f0 (304 bytes) animates the silo only for stock 1. The shield
  at 0x45b0c0 (288 bytes) restores 0x100 raw health up to the maximum.
  Action 5 creates effect 17 at the tile centre and subtracts 0x1c00.

### Extended campaign orders

Verified by [the order and campaign probes](qemu-probe.md#extended-campaign-orders).
At 0x4241c2 the kept-order path uses x × 128 + y directly as a
byte index from 0x8352f0, even when x and y are pixels. Only a value
of 1 makes 0x4241cd read the second byte at 0x6d3920 plus that index.
The caller can therefore read a path search row at 0x6e75c0. If
either test rejects the destination, 0x4241dd calls 0x424460, then
shifts both result words left five.

* In G2 frame 2,045 five orders pass (1420,1932). This reads
  0x86207c, GameText row 157 byte 12. G6 reaches 0x86e37c, the
  overlay at 0x85237c, the flame at 0x85257c and the gap at 0x87a3fc.
  0x40f73c stops at 0x87a3f0. G7 reads 0x875a7c among the unused
  0x9c-byte peer records. B3 reads 0x859d7c in the command words
  cleared at 0x435f05. In G3 frame 2,117, (3468,2700) reads 0x8a237c
  in the third work area at 0x87ac90. 0x446450 resets only the first
  dword at stride 0x10d00. No incoming call or code pointer to
  0x447030, which allocates those areas, was found. The zero values
  are inferred from the PE's BSS layout and the identified writers.
  The resulting orders are verified. Other unknown addresses still stop.
* The 0x46b43b walk in B1 frame 2,380 takes a mixed list at 0x4c2350.
  0x46b48a reads node +0xc even when it points at building 3,
  0x806090. Its +0x18 and +0x1c dwords are shifted right 21 as if
  they were unit coordinates. 0x46b532 then uses the unit with the
  same index. In frame 2,498 a shot crossing the left edge reads
  0x83527a and 0x835279 in the ranks and 0x8351f9 and 0x835179 in
  the zero-filled gaps around the update counter at 0x8351d0.
* G9 frame 4,037 supplies (1036,524), reading 0x855afc within the
  80 × 80 dependency words at 0x8532e0. 0x4025fd and 0x40283e fill
  this table from VDepend.dat. Changing the byte can keep the order
  unchanged instead of entering the search.
* G13 frame 3,845 passes (268,3596). The first byte is 0x83e6fc
  in the tile selector at 0x83e4e0. A 1 would read 0x6dcd2c
  in the editor's macro terrain. G15 frame 2,429 passes (1292,268)
  and reads the radar at 0x85d9fc. B4 frame 4,349 passes (2188,1676)
  and reads 0x879f7c. The gap from 0x879cb2 up to 0x87a310 is
  inferred zero. The observed branch and destination are verified.
* B15 frame 3,581 passes (2188,780) for unit 14. QEMU reads
  0x879bfc as zero. An additional capture confirmed all 6,400 bytes
  from 0x8783b0 to the turn word 0x879cb0 were zero in this frame.
  No direct writer was found after the dword array at 0x878390
  (0x44807b). Frame 3,773 passes (652,1548) for unit 11 and indexes 0x849efc in the ownership grid at
  0x8464f0. A 1 would make the occupancy test reach a path row.
* The action observed by the input probe is the operand of the key
  comparison at 0x417d05. The storage is reused at 0x41a921. A late
  read reported a spurious key on G2's first pickup spawn at 1,667.

### Computer bases and team display

Verified by [the team probes](qemu-probe.md#computer-bases-and-team-display).
0x448e00 (896 FPO bytes) makes six passes at decreasing widths.
The initial offsets are two effects draws masked by 15 and multiplied
by seven. Later passes draw y then x with mask 7 and multiply by four.
Only the first row of each pass starts at that x. 0x448fc8 appends
strict improvements in the distance score to the 51 records at
0x4e0ae0, 0x4e0938 and 0x4e0a00. It starts with the last candidate
and may replace it on each low bit, stopping on a two-bit result of
2. Failed placement restarts the search. The successful site sets
the team centre to (x+2, y+1). In flag mode, 0x447f74 goes through
0x421d40 and 0x4226dc to set four tiles and create object 44.
The startup and in-mission callers restore both random cursors.

0x41a9cd through 0x41abc3 draws team icons from 0x4afbd8. More
than one player and no local contract produces rank and name.
Mode 2 overwrites the same buffer with rank, name and kills even
when that first formatting call was skipped. The row increment is
12 at resolution 1 and 9 otherwise. The redraw is five by three at
camera y+5.

### Fades and radial lights

Verified by [the surface comparison](qemu-probe.md#fades-and-radial-lights).
The jump tables at 0x496718 and 0x496770 select command 19 at
0x49666f. Its producer is 0x493150, including the calls at 0x41bc49,
0x41be05 and 0x41be1c. 0x498650 clamps y to 0..16 and expands x
through the single-pixel palette. It fills both 1,024-word scratch
buffers before testing the clip height. The blend works in pairs
across 640 pixels per visible row.

At 0x49776e the descriptor receives two dword tables of roots and a
word table of cosines, truncated to integers. The double at 0x4aaa80
is 0.02453125. Commands 15 and 16 use the low word at +0x43c +
4 × radial index. Rounding can index 256 or 257 and then reads the
cosines at +0x83c and +0x840. For command 16, 0x49b420 multiplies
two cosine words at indices ((radius word >> 7) − phase) & 255 and
radius word >> 9, then shifts right four.

Command 20 at 0x496680 passes a count followed by 16-byte entries.
0x49baa0 writes every resolved colour pair back to entry +8 before
drawing any points. The y pitch is 640 bytes. The jump at 0x49bb0d
uses offsets 0x20 through 0x200. Even the last case stores twice the
masked half colour. Producers in a normal mission for commands 16
and 20 remain unknown.

### Ground contact and delayed blast damage

Verified in [the overrun and blast probes](qemu-probe.md#ground-contact-and-delayed-blast-damage).
The ground callback calls 0x454690 (1,264 FPO bytes) before moving.
It clears unit +0x8c and checks cloaking at +0x652. 0x4546f7–0x4548df
searches a clipped five by five square. An enemy doubles the loss at
+0x654. Attack order 3 alone uses the single step. The low-health
override uses the signed maximum at +0x14 divided by three **before**
conversion to fixed point. It writes 20 plus the low four bits of the
frame number.

A moving unit with nonzero rule +0x1c checks the centre cell first.
Any mark there suppresses all eight neighbours. In the centre an enemy
with zero rule +0x1c dies irrespective of distance. In adjacent cells
the pixel distance must be at most 30. The store to +0x10 is −65,536.
The mine test also runs at rest. Tiles 0x3e5 and 0x3e6 create effect 4
at the tile centre, apply unit rule 9 +0xa minus ten, and select one of
eight replacements by (tile x + unit index) & 7. The shifts of SI at
0x454afd and DI at 0x454b03 survive until 0x454b50 and 0x454b56. The
positional sound 3 at 0x416e20 thus receives the pixel origin even
though the cloak sound 57 receives cell coordinates.

0x45b5a0 visits buildings and then units at stride seven. The comparisons
at 0x45b91a and 0x45ba6e use inclusive signed last indices 0x83a402
and 0x6e5b38. In B3 frame 4,619, slot 11 (type 29, phase zero) finds
unit 0 with 350 HP. The requested damage is 530. With 0x71667c set to
one, 0x42bd90 submits command 14 at ring position 61 and advances to
62. It stores −180 HP in fixed point in the packet without changing
the unit yet. Applying damage here used three extra CRT random values
for smoke. At 0x445d11 the receiver invokes damage and writes the
transmitted health **after** the shield and smoke effects.

### Computer card selection

Verified in [the AI hand probe](qemu-probe.md#computer-card-selection).
0x44da70 (1,056 FPO bytes) reaches 0x44d960 for targeted cards. At
0x44da10 the scores use two separate 12-byte records at 0x4c20d0.
Each score is signed byte +6 minus signed byte +7. The previous card
survives only if its score is strictly greater. If both lookups refer
to one temporary, hand 821 incorrectly chooses 40 in place of 16.
The comparison also covers the record preceding the table for card −1.

### Map and weapon editor

Verified under [QEMU](qemu-probe.md#map-and-weapon-editor). Shift and
Escape at 0x41c210 set 0x7ffe50. 0x4190cb calls 0x4368a0 on the
following step. This EBP routine ends at 0x438c09. Its dialog 0x438c10
has 736 FPO bytes and no arguments. The file writer 0x408440 has 64
FPO bytes with 12 argument bytes. The renderer and the editor share
the same tile, ownership, ore and occupancy storage.

* The alternate flag at 0x4b65ec exchanges the tile grid at 0x773450
  with the selector at 0x83e4e0. 0x4b65e8 holds the current tile.
  A right drag fills the 40 × 40 tile and terrain arrays 0x4dc680
  and 0x4df400. Placement and erase update separate x, y and type
  words. At index zero the deletion skips moving the last record.
* Selecting the previous macro with no stored macros gives index −1
  at 0x437c0a. It reads the padding at 0x6dd19e and the last
  occupancy word at 0x6d791e. The preceding tile and land reads
  reach input history at 0x6cdf6e and the grid at 0x6d77ce.
* Shift and Control select the next land or coordinate pass. Ore
  generation at 0x46efc7 can address the adjacent flag bank pointers
  and the unused single-player words at 0x839340. The map writer
  at 0x437e76 puts the count in the last word of MAPCX and only
  writes MAPCX, MAPCY and MAPCT. Loading also reads MAPT, MAPO and MAPL.
* F4 tests 0x71b45c but clears F10 at 0x71b468. Weapon preview draws
  unit 179 through the ordinary unit callbacks. It changes the body
  or turret angle by 0x20000 with mask 0x3f0000. F4, Escape and X
  write TOX, TOY, W1OX, W1OY, W2OX and W2OY. X or Shift+Escape leaves
  the editor when the alternate flag is clear.

### Capture keys

Verified at 0x41bedf–0x41c210 by [the file comparisons](qemu-probe.md#capture-keys).
Shift+G clears G. If Control and S are also held, the RAW path runs
second. S stays set. The counter 0x4b5660 increments as a word and is
sign-extended for `PIC%03d`. A failed BMP open still consumes a number.

* For 0x50748c = 1 the wrapper 0x497250 (32 FPO bytes) calls
  0x49a9f0 (304 bytes) on the surface at 0x4d8a24. The 54-byte
  header at 0x4d8ad0 specifies two bytes more than the file length.
  At 0x49aa40 the first BGR row begins at +0x96000. The encoder
  walks rows 480 through 1 of a 640 × 480 image. The extra row is
  an explicit input, zero in the isolated guest. Its contents on a
  Windows display surface are unknown.
* The other depth calls 0x46ff80 (800 FPO bytes), 0x4702a0 (96)
  and 0x470300 (1,296). 0x470da0 calls 0x416f70 and 0x494a20,
  which clears AL even with a populated back buffer. 0x4708e0 packs
  the LZW codes. 0x470bd0, 0x470c70 and 0x470cf0 operate on the
  prefix and hash tables. 0x470e00 writes nine bytes after the GIF
  terminator from the preceding stack frame, beginning with the
  low word of return PC 0x41bfcd.
* Indexed RAW repeats palette entry zero 640 × 480 times. High
  colour RAW emits 320 × 240 RGB triples averaged from four calls
  to 0x4948a0, a bare RET. At 0x41c054 EAX is the opened stream
  on the first pixel, then the last one-byte fwrite result. Two
  samples retain AL only, and the fourth uses x + 1. The default
  stream 0x4d98e8 is inferred from 0x49e59b and 0x49fb50, three
  32-byte slots after 0x4d9888. The probe also supplies 0x18a0fc.

### Gameplay music requests

Verified by [gameplay with sound](qemu-probe.md#gameplay-with-sound).
0x416f90 writes the requested order to 0x4b565c before 0x489696.
0x41cf7f starts at zero. Card IDs 1, 30 and 31 request order 27
at 0x442252. Card 6 requests it at 0x442825 unless bit 0x40000
prevents the effect. With the selector set to one, order 27 leaves
26 in the tracker. Type 29 requests 34 and 28 at 0x45b620 and
0x45bc51. 0x46f6b0 handles the card effects at explicit pan,
including the pair at 32 and 160. 0x417866 plays sample 47 only
after decrementing the alarm and cooldown. 0x421ed0 and 0x421f16
play 49 for insufficient local funds with and without a discount.

## Display command dispatch

Verified in `check-display-queue`, `check-ray`, `check-surface-commands`
and the menu comparisons. 0x496140 (1,696 FPO bytes, eight argument
bytes) reads 28-byte commands. At 0x496194 it subtracts one from the
low byte at +24. Index bytes at 0x496770 select targets at 0x496718.
Zero, 2, 21–98 and 101–255 go to 0x4966f5 without drawing.

| Selector | Consumer |
|---|---|
| 1, 4, 7, 9, 12, 99, 100 | Sparse sprite at 0x499c50 with modes 8, 7, 4, 8, 8, 12, 11 respectively |
| 3, 8 | One colour or a radar image |
| 5, 6, 18 | Terrain at 0x4967e0, light grid at 0x496950, light bounds |
| 10, 14 | Selection or corners, filled box |
| 11, 13 | Clip height, remap bank |
| 15, 16, 17, 19, 20 | Radial light, its alternate blend, bolt, fade, light points |

- 0x4994e1 and 0x499514 use packed pairs at descriptor +0x38 for
  mode 4 even with remap enabled. So does 0x4995b2 in unremapped mode
  8. The index is the little-endian word in the source. A final odd
  pixel takes the low word. The installed pair builder at 0x497ec0
  makes that word independent of the next byte. Boxes at 0x496558
  use 257 times the absolute index. The two halves alternate from
  the clipped start. 0x49649f and 0x4964cd use the low half.
- 0x49a130 saves the cursor runs at +0x1a5c before drawing any of them.
  0x49a3ac advances the destination for clipped pixels on the left.
  Ordinary flips pass zero at 0x493f88. Cursor drawing uses the single
  colour table at +0x34.
- For a large enough interior 0x4981f3 fills all 1,024 words at +0xa5c
  with 2 and all 1,024 at +0x125c with the selection colour. The rounded
  coordinates at 0x4982f0 can shade the border as well. Menu fields and
  sliders reach the same buffers via 0x496c7f. The adjacent word can
  subsequently be read by a short span at 0x499719 or 0x4999cf.
- The call to UpDateMapAnim at 0x41817b reaches RET at 0x41ea90.
  The three cloud positions at 0x4b5bc0 and 0x4b5bd8 advance by the
  velocities at 0x4b5bf0 and 0x4b5c08 on even game times, 0x425c40
  through 0x425c92. S9 checks the bounds. No sprite submission was
  found for these coordinates in the pinned executable.

## Music levels across device changes

Verified in `check-transition-audio` with scripted waveOut positions.
The mission calls 0x41d217 with BGM playing. The ramp at 0x41d26a
sets target zero and speed one, then waits 1,200 ms before the two
stops at 0x46f800 and 0x46fbc0. The device close at 0x486eda has
1,100 ms on each side before 0x46f580. The tracker tick and tick
remainder survive. 0x489747 writes 128 only to current level 0x5492cf.
The step at +1 and target at +2 survive across devices. 0x489d67
through 0x489d6d skip the setter on equality, including the step.

The mission sets its levels at 0x414cad and 0x414cb7. The title
sets current music at 0x451355 and the menu calls its setter at
0x45147c before direct stores at 0x451490. The movie writes zero
at 0x40e652, calls the setter at 0x40e6c4 and writes the current
level at 0x40e6d2. 0x41d4cc calls the setter for the credits and
0x41d4d9 through 0x41d4e3 copy the two current levels. With volume
128 and an unfinished movie fade the prior negative step remains
active. At the first credits callback current music was 84 for
11,025 Hz mono 8-bit and 99 for 44,100 Hz stereo 16-bit. Resetting
the whole ramp at open instead yielded 128 in both cases.

## Window events and display lifetime

Verified on the success path with the PE window procedure 0x4052c0
(3,184 FPO bytes, 16 bytes of parameters), the RGB565 device objects
and controlled import results. The SDL host maps one event at a time.
Window origin, physical layout and activation order are test inputs.

| Message | Observed operation |
|---|---|
| WM_KEYDOWN / WM_KEYUP | 0x405747 and 0x40577d store one or zero in the word array at 0x71b3e0. Index by the scan byte in bits 16–23 of LPARAM and add 128 for bit 24. |
| WM_NCHITTEST | 0x4056dd stores the two signed screen-coordinate words at 0x4aea3c and 0x4aea40. |
| Left and right button down / up | 0x40570f–0x405742 store one or zero at 0x4aea44 or 0x4aea48. Middle button leaves these words unchanged. |
| WM_KILLFOCUS | At 0x405470, when the input wait at 0x507364 is zero, 0x4940d0 drops the lock at 0x4d7dc0, primary at 0x4d7db8, device at 0x4d7db4 and descriptor at 0x4d8a24 via 0x495e20. The wait becomes one. |
| WM_SETFOCUS | 0x4053b2 sets 0x4aea54 and clears 0x4aea50. With a wait of one, 0x405427 calls 0x493d20, clears the wait and sets the redraw inhibit at 0x9e2570. |
| WM_ACTIVATEAPP | 0x40550d–0x405654 uses IsIconic independently of the active flag. With 0x5474a8 different from one, a new minimize releases the display. When 0x6e5a60 is set and 0x9e2570 is clear, 0x405596–0x4055a2 can sleep for 20 ms 100 times. Repeated iconic activation still yields with Sleep(0). |

The loaded application has 0x4d85ac set at 0x45113f or 0x4511cc
and a display allocation at 0x4d85a8. With scripted DirectDrawCreate
(0xac43e8) and surface methods, 0x493d20 rebuilds the device, including
0x495d70, height 480 at 0x49773c and a cleared cursor bank at 0x497863.
0x493d25–0x493d36 clears the three command counts while preserving
status and command bytes. The SDL implementation keeps ownership of the
pixels while dropping the game-side references. The host yield inside
the window procedure must not dispatch a second event recursively.

The comparison pairs SDL focus loss with deactivation followed by
WM_KILLFOCUS. It exercises both orders of focus gain and restore.
System-key messages reach the other dispatch path at 0x4057b3. The
test pairs ordinary key messages only. Native layout, system shortcuts,
driver failures and real focus ordering are unknown.

## Mission retry and the first submission

Verified in G1 and B1. At 0x4515e9 the caller sets ESI to one and
frees old banks. The retry path enters at 0x4515fb, stores 321 at
0x4b95e8 and calls InitGame at 0x451646. At 0x451656 the call to
0x41cd90 reaches 0x492b70. The three pointers at 0x4d7dd4, 0x4d7dd8
and 0x4d7ddc receive 0xa580c0, 0xa660c8 and 0xa740d0. The stores
at 0x492b90, 0x492b95 and 0x492b9a clear their counts at offset four.
The status dwords at offset zero and the command bytes starting at
offset eight survive.

0x492ba0 rotates the queue being built. 0x492c00 submits the previous
one. When the old mission ends after a multiple of three submissions,
the last active queue occupies slot zero. Before the fix, the port
cleared only the header counts. Its renderer drew slot zero again on
the first retry frame. G1 pixel (0,0) was 14791 instead of black.
After the two startup draws, the guest CRT state at 0x4d97f0 was
3263689028. Two extra particle updates took the port to 2447550942.
Clearing the renderer's three counts as well gives the original image
and random sequence. See [the retry comparison](qemu-probe.md#defeat-and-retry).

## Orders and vehicle marks at the map edge

Verified against the [group, window and occupancy comparisons](qemu-probe.md#orders-at-the-map-edge).
These reads and writes use original addresses in the pinned image.
The C++ implementation maps them to the corresponding records so they
remain independent of host pointer size and structure alignment.

- On release at 0x463d49 the building scan can run through 798. When
  the destination is blocked at 0x464089 and 0x6dd208 is nonzero,
  0x46409f pushes the exit index in ESI. At 0x424497 and 0x42449d,
  index 799 with stride 0x6d0 reads signed dwords 0x7d4158 and
  0x7d415c inside the queue at 0x79fdf0. The arithmetic shifts by
  21 precede the sign comparisons in `find_good_dest`. Changing the
  queue can therefore change the destination with identical units.
- At 0x46420c and 0x464213 the signed word offsets from 0x4b0c00
  and 0x4b0c50 are added to the cell. The byte read at 0x464221 is
  unconditional, even when the candidate has a negative column. G13
  frame 59 made 45 such reads, including 0x83529a and 0x83521b.
  G7 frame 766 reached 0x8351d0, whose low byte was 254, and the high
  bytes of 0x835250. B10 and B8 reached 0x8350ec before the key array.
  The writes at 0x44a966 and 0x44aa07 are skipped by 0x44a873 for a
  single player. G6 projectiles at 0x42a6f7 also reached 0x83507b,
  0x83507c, 0x8350fc and 0x8350fd over frames 1,145–1,148.
  `terrain_byte` uses the two 55-word reset tables' second base,
  0x835060, and the live counters, ranks and profile fields.
- An empty Shift drag can restore the saved stack word at 0x460f10.
  In G11 it held 1520 on release, so 0x41f195 and 0x45f470 use
  0x907110 in the reservation grid at 0x9014a0. The owner word there
  was 0xffff on frames 96–120. If that word matches the player,
  +0xc gates the three icons. A click writes weapon, range and delay
  at +0x94, +0x92 and +0x96. In B13 a dead group leader left −1
  in 0x78bd70. The friendly hover check at 0x4652c7 then used the
  type word 0x67f742 in MAPO. The V key checks 0x6df160 as a fallback
  at 0x463241 but reads the position from 0x67f758 and 0x67f75c.
- At camera X = 108 the last rendered column is 127. Both
  0x4969ac and 0x496a40 fetch the next column at byte displacements
  0x100 and 0x102. Past the light grid are the pointer stored at
  0x67ad80 by 0x4128c0 or 0x4128d4, twelve zero bytes, then the
  saved words at 0x67ad90 (clear at 0x435f41, save range 175).
  G15 at Y = 0 read 0x3d0e and 0x0299 from the troop2d pointer
  0x02993d0e. This address depends on the graphics allocation base
  0x02400000 in the reference environment. Native Windows addresses
  remain unknown.
- 0x452b24 checks the central cell. A vehicle with zero altitude and
  a nonzero type-table word +0x1c also claims the left and right cells
  in that order at 0x452ba3 and 0x452bba. Only a zero byte changes.
  The value is the low byte of the unit index plus one. At x = 0
  these 128 bytes include the end of the editor tile table, the
  fire2 pointer at 0x6d3914 and eight bytes following it. At x = 127
  they include macro heights (0x6d7920), twelve intervening bytes
  and the first sixteen macro land bytes (0x6d7990). In G13 unit 1
  wrote 2 to 0x6d7932 on frame 1,105. The original read 2 there on
  each of the following 42 frames. The same storage is visible to
  site searches, kept orders and the editor.

## Missed shots west of the map

Verified by [the projectile comparison](qemu-probe.md#shots-and-indoor-selection).
In 0x42a140, 0x42a6f7 loads BL from `0x8352f0 + EAX + EDX`.
0x42a6fe compares that byte with 4. Equality jumps to 0x42b11c.
The signed displacement is still `128 * column + row` when the
shot leaves the map. Clamping the column changes damage orders
and consumption of the random stream.

In G6 a sequence of group moves and shots reached 0x83500d on
frames 759 and 760. On frame 761 the reads at 0x834f8c and
0x834f8d returned 0x86 and 0x59 from the live selection bank
pointer. The next columns reached the counts at 0x834a80, down to
0x834b07. Other G6 runs reached 0x834f91 and the first padding
byte 0x834f92, and 0x834ffc and 0x834ffd.

`terrain_byte` in `source/core/unit_update.cpp` extracts the
little-endian byte at the original address. The table gives the
intervening storage and the instructions that identify each field.

| Address | Source | Evidence |
|---|---|---|
| 0x834a80 | 640 team count words | End at 0x834f80, also recorded by the damage check |
| 0x834f80, 0x834f84 | Message timer word and random seed dword | 0x41743a, 0x4155f5 |
| 0x834f88, 0x834f8a | Team count word and overlay word | 0x403d56, 0x41324e |
| 0x834f8c, 0x834f90 | Selection bank pointer and selection mode | G6 trace and save range 34 |
| 0x834f94, 0x834fa0 | Outgoing queue tail and eight team counts | 0x4019a3, 0x4160ed |
| 0x834fb0, 0x834fb2, 0x834fb4 | Text input flag and two screen words | 0x417d13, 0x41511a, 0x415113 |
| 0x835030, 0x835034 | Last tile dword and slot request word | 0x4102d1, 0x40dc30 |
| 0x835040, 0x835060 | Ten vehicle indices and 55 reset words | 0x425179, 0x40fd1a |
| 0x8350d0, 0x8350e0 | Eight team words and message length | 0x447c1b, 0x417471 |

The intervening padding reads zero in the controlled image. Its
extent is inferred from field widths and the adjacent writers.
The pointer values come from the QEMU allocation layout.

## Indoor panel indices and missing group members

Verified by [selection and window replays](qemu-probe.md#shots-and-indoor-selection).
The empty Shift drag at 0x460f10 can leave the final visible object's
sort X in both selection words. The next building panel pass at
0x41f195 compares the word at `0x67fe10 + 0x6d0 * int16(0x78bd70)`
with the local player. 0x41f1a2 tests word +0xc. The matching click
path at 0x45f470 can write +0x94, +0x92, then +0x96 through the same
index. The real storage can belong to another subsystem.

- G14 at camera (5, 24) and G5 at (5, 93) gave index 240 at
  0x6e6110, in the MAPCY layer loaded at 0x402d61 and read at
  0x42172b. B5 at (37, 11) gave index 1104 at 0x855f10 in the
  vehicle dependency table loaded at 0x40283e. Both pairs of words
  were zero. With owner and activity set to one in the click probe,
  the PE wrote through both indices. The port retains the new bytes
  in the map layer and the table.
- In B5 at (31, 9) and G11 at (13, 47), index 912 gave 0xffff for
  the last effect at 0x804310 and zero at 0x80431c.
- B10 at (68, 12) and G14 at (68, 32) gave index 2128 at 0xa09f10.
  Slots 3020 and 3023 in the 5,000 pointers cleared at 0x407f27
  were empty. G5 at (54, 19) and B5 at (68, 32) gave 2160 at
  0xa17910, offset 16 in row 67 of the multiplayer descriptions.
  0x4514d1 checks for menu result 234 before entering 0x440450.
  The call from 0x4404e9 to 0x404f30 uses base 0xa13600 at 0x404fdf
  and a 256-byte stride at 0x405045. These rows remained zero in
  the single-player replays.
- In B5 the index 592 read 104 and 107 at 0x77bf10 in the inverse
  radar table. G5 index 1232 read two zero words at 0x88c710. G8
  index 2032 reached light record 40 at 0x9e1110.
- The G14 index 2384 uses 0xa76f10. Draw buffers start at
  0xa580c0 with stride 0xe008. A buffer has two dwords followed
  by 2,048 commands. Resetting its count leaves the old records.
  The third buffer must remain addressable while another is current.
- B5 index 2576 reached the resource section at 0xac8b10.
  B10 and G14 index 2608 read 0x3e1c and 0x3e5c in the relocation
  section at 0xad6510. `game_tables.cpp` reads those spans at file
  offsets derived from section mappings 0xac6000 → 0xd9800 and
  0xac9000 → 0xdc800.
- In G14 the index 3824 reaches 0xcdc110. This exceeds the end of
  the image at 0xade000. A probe with files immediately after the
  image read 18 and 17. Moving those files past 0xd50000 changed
  the two words to zero. Both runs gave identical comparison output
  for all 120 frames. The port uses the cleared QEMU region here.
  Accessibility and contents on native Windows are **unknown**.
- B7 can release a card while mode 3 still has primary −1. 0x4626d6
  reads the type at 0x67f742 before trying a fallback. 0x4626dd
  tests bit 3 at 0x67fdc9, then 0x462774 reads 0x67f740. In the
  short replay all three reads give zero, and the count is zero.
  In G15 frame 3,415 the count was one but slot zero was itself
  −1. After skipping the missing member, 0x462d0b reads the owner
  at 0x67f740 again. A mismatch clears the cursor when allowed
  and calls 0x460680 at 0x462d27. Changing that test sets 0x6dd230
  to 10 in the focused comparison where the original leaves zero.

## Arrival and victory in B10

Verified in [two input replays](qemu-probe.md#victory-through-player-input)
through the first 120 frames of B11. The BMission 10 section has
HowToWin 999, TriggerType1 3, TriggerVal1 1986297703 (0x76647f67)
and TriggerEffect1 7. The four bytes from high to low give left 118,
top 100, right 127 and bottom 103.

0x4181bd selects the first nonzero type at 0x70d880. The scan at
0x418299 compares the team word at unit +0 with 0x668ccc. Every
local match sets the temporary state to one before the coordinate
test, so the last matching unit decides. The signed positions at
+0x18 and +0x1c shift right 21. All four comparisons at
0x4182c0–0x4182e0 include equality. On the button 2 route, unit
index 2 reached (118, 103) at the end of frame 2332. On frame
2333, 0x4182fc cleared the type and effect 7 at 0x4185df wrote
one to 0x9e2d84.

0x41a7a4 adds the current step, three here, to 0x4b56f8. With a
positive timer and the guard at 0x90a270 clear, 0x41a747 calls
0x46f640 for slot 46 on frame 2334. The comparison with 240 at
0x41a6e1 precedes the addition, so the first notice goes into
the display queue on frame 2413. The exit test at 0x41c733 follows
the addition and requires more than 480. On frame 2493, 0x41c75b
increments the word at 0x8574f8 to 11, 0x41c76b stores 123 at
0x4b95e8 and 0x41c77c clears 0x6e5a60. The final submission still
runs before 0x41d217. See [the return path](#mission-return-and-repeated-initialization).

## Effect channels across device changes

Verified in [B10 and B11](qemu-probe.md#sound-from-victory-to-the-next-mission)
and [a menu restart](qemu-probe.md#effects-across-an-unload). 0x4894ee
clears the channel area during initialization at 0x48944d. The count
at 0x5492d8 reserves eight records starting at 0x54777c with stride
80. 0x489e82 sets up the enable masks. The XM reset at 0x48972a and
stop at 0x4897ec start after these records. 0x489623 clears the device
flag at 0x54931b. 0x4882bf applies one of two master levels according
to the dword at +76, written with the start tick by the effect player.

| Decimal offset | Compared value |
|---|---|
| 4, 8, 12, 16 | Subtract sample base at +4 from loop, end and cursor. Addresses are in sample units. |
| 21, 23, 24 | Phase, fractional and whole step |
| 25, 26, 36 | Pan, level and format flags |
| 53, 57, 58 | Master, active mask and enable mask |
| 61, 73, 75, 76 | First gain, envelope, second gain and start tick |

At the end of B10 all eight channels were inactive. Five kept their
pan and start tick through the movie. On the button 0 route channel
index 0 still held tick 5935, pan 64 and level 64. Even an inactive
channel can differ in its master after a transition.

0x46fbc0 stops playback and closes waveOut at 0x486eda, then releases
the samples. The controlled guest free keeps the bytes readable.
In the menu test the slow sample's cursor moved from 495 before
stop to 4457 after unload with active mask 255, then to 7174 after
opening the second menu. Playback finished at 8220. In
`music_playback.cpp` the port saves the eight records on close and
copies any still active sample into owned storage before releasing
the bank. The playback cursor continues in sample units. The contents
of freed native Windows allocations remain unknown.

## Effects on tick zero

Verified by [two checks with sound enabled](qemu-probe.md#effects-before-the-first-timer).
0x489b01 saves the current tick in the dword at channel offset 76.
A sample can start before the first 125 ms callback with this value
still zero. The record stays in one of the eight reserved positions
even when the mixer treats it as music.

* 0x48833d visits the channels at the tick boundary. The master at
  +53 is the current music level shifted right one for tick zero and
  half the current effect level for a nonzero tick. A volume ramp can
  change it several times within a single callback.
* 0x48892d adds the XM count at 0x5492d7 and the reserved count at
  0x5492d8. The loop steps down by 80 at 0x488b51, reaching the XM
  records in reverse order followed by the reserved ones in reverse
  order. 0x488982 tests +57 and 0x48898f skips a nonzero +76.
* 0x488c7e skips a zero +76 in the effects pass. A sample with that
  start tick thus advances with the music cursor, including any
  fractional remainder. A later request can reuse the slot with a
  nonzero start tick.

`WaveOutput::advance_music` passes the eight records by reference
through `XmTracker::render` to `render_music`. Both the scalar and
stereo MMX paths operate on the same records as the second pass.
In the G8 and G14 starts the effect at index 5 had length 24,751.
G8 had pan 160 and level 31. G14 had pan 27 and level 55. B2, G6,
G7 and G12 used index 0 with length 20,947, pan 64 and level 64.

## Selection backups by caller

Verified using the [short window replays](qemu-probe.md#shift-drag-after-a-selection)
and the guest stack writes on the five long replays. 0x460c16 skips
saving the previous unit and count when Shift is held. If the scan
leaves 0x78bd70 equal to −1, 0x460f10 still reads the dword at ESP+16.
The low word supplies 0x78bd70 and then 0x858514. The high word
supplies 0x6dd208. A count of one with a valid first member can then
replace 0x78bd70 alone. The data depends on the path to 0x460680.

Offsets below are relative to ESP at 0x418c2f. They include the return
addresses and the register saves in the intervening functions.

| Offset | Call path | Last write on a verified path |
|---|---|---|
| −0x4c | Direct at 0x45fc2b | 0x41df01 pushes EDI from the last sort comparison. The card panel can overwrite it at 0x41f794. |
| −0x68 | Pinned HQ via 0x45fa82 and 0x465ec1 | 0x41df10 calls the CRT copy. 0x49d4ca pushes EBX. |
| −0x78 | Building at 0x462639 | 0x430f87 leaves a return address. Later calls can save ESI here from a label or redraw. |
| −0x94 | Selected HQ via 0x462583 and 0x465ec1 | 0x41f0c1 pushes EDI. When the HQ label is visible the call at 0x461c20 reaches 0x41e92b with ESI equal to 224 times the building index. |
| −0x98 | Selected unit at 0x462d27 | 0x41f86d pushes the side icon Y, 32 times the height in cells plus 24. |

0x418a3a sign-extends the Y word of the current maximum into EBX
before comparing it with the next candidate. A sort with zero or
one entry leaves EBX unchanged. On the empty B2 view the previous
write at 0x418623 left 128 plus the low two bits of 0x6df3b0. The
pinned panel swaps its selection back into 0x4e15e4 and 0x4e0d40,
so the live player selection alone would miss this result.

For a healthy enemy wall the final health bar call to 0x4935e0 leaves
0x430f8c. The medium and low branches have return addresses 0x431033
and 0x430fe7 by disassembly. A wide building can instead leave the
byte offset in the building table via 0x43212e and 0x41e92b. The
primary tag at 0x461bc8 reaches 0x4945a4 with this same offset.
For a numeric label the string copy at 0x461ce7 advances ESI past
the GameText row's terminator. Its value survives until the text call
at 0x461ff4. In B2 this left 0x862167 on a clipped power plant.

On a fully visible power plant the later text call at 0x4622f8
overwrites the same slot. 0x49f830 leaves EDX pointing to the CRT
stream in the caller's stack frame. 0x462018 replaces DX with the
building label Y. 0x462036 shifts AX by five and 0x462049 adds the
full registers and subtracts two. The final subtraction of three
affects only SI. This gives 0x003f0053 for Y 24 and height 2 with
the controlled ESP of 0x3fed68 at 0x418c2f. Moving the initial guest
stack from 0x3ff000 to 0x3bf000 changed only the restored count from
63 to 59 in the 120-frame trace. The port uses the controlled guest
address. That high word on a native Windows stack remains unknown.
The port records the known writes in `MissionStep::DragStack` and
reports 0x460f10 if a required slot has no known writer.

## Campaign state in a live slot

**Verified with [save and reload after orders](qemu-probe.md#save-and-reload-after-orders).**
In B15 variant 0 the first difference reported at frame 120 was byte
260 of the compression predictor. Comparing the uncompressed streams
located all 104 differing bytes in [entry 26](save-format.md#ordered-state-spans).
At 0x80644c (building 7, offset 0x3c) the PE wrote 0x029be9a0 in the current reference. The
port had written 0x78, the renderer's index for the same sprite bank.

0x4324b7 writes 0x2bc00 bytes at 0x805df0. The 800 records have stride
0xe0. 0x433e17 restores them and 0x433eee repairs the callback at +0x94.
It leaves the two animation addresses intact. 0x41edae reads +0x3c,
0x41ef27–0x41ef2d copy it to +0x40 and 0x41edf7 clears +0x40 on the
other branch. These are the writers of the current bank.

| Instruction | Pointer cell | File |
|---|---|---|
| 0x4590b5 | 0x6dd274 | mineanim.bim |
| 0x45a57b | 0x71669c | gunanim.bim |
| 0x45a5c7 | 0x753430 | supertop.bim |
| 0x45a5f2 | 0x753418 | cgun.bim |

`SaveGame::transfer` uses `GraphicMemory::mission_address` for these
two dwords and resolves them back to indices when the banks are present.
The controlled allocations start at 0x02400000. Native heap addresses are
unknown. No saved dword is used as a host pointer.

In G2 and G3 the first differing byte was at stream offset 0x033ac6,
entry 22. 0x40f4f7 calls 0x402ae0. 0x402d8e copies the MAPCX tail
word and 0x402d99 calls 0x421740 to rebuild the coordinate list. After
briefing, 0x40facd clears ESI and 0x40faeb stores SI to 0x754f74.
This leaves the list and prepared type grid in place. 0x43245e and
0x433dbe pass the address of this same word to the writer and reader.
The original saved zero where a second copy in the port held 5 or 3.
Mission start, saves and the map editor (0x437e76) now share
`MapLayers::coordinate_count`.

## Loading a slot during a mission

**Verified.** [G1 to B15](qemu-probe.md#loading-another-mission-through-options)
starts in G1 with the menu's random state. At 0x41c899 the Escape
word is nonzero. 0x41c9e5 enters 0x43f7f0 (1,184 FPO bytes, no
arguments). 0x43fb0d initializes 0x835034 to −1 and 0x43fb1b calls
0x40e1d0. On return the slot is 3. 0x43fb2e sets 0x4b95e8 to 123
and 0x43fb3f clears the run word at 0x6e5a60. This ends iteration 21.

The call at 0x41d399 to 0x408110 (144 FPO bytes, no arguments)
precedes the next InitGame. 0x40815b clears pointers in 0xa06fe0,
0x408172 zeroes the allocation count at 0x4aebdc, and 0x40818b
resets the arena cursor. During the next initialization 0x40f394
calls 0x435580 (2,608 FPO bytes, no arguments). 0x435639–0x435643
zero 0xaf00 dwords starting at 0x805df0. The original never dereferences
the animation pointers in those retired rows.

The five opens at 0x433aeb in the B15 replay show the following
allocation counts. See [the load sites](save-format.md#slot-selection-and-mission-flow)
for their order.

| Caller | 0x4aebdc |
|---|---:|
| 0x40f4b2 | 0 |
| 0x40ff65 | 3 |
| 0x416941 | 150 |
| 0x416ce9 | 150 |
| 0x41cf21 | 150 |

The second read has only the briefing entries. Checking for a nonempty
table allowed lookups of indices 44 and 120 from G1. The port now
resolves an animation only while its index belongs to the current
allocation table. B15 resumes on map 34 with the slot reset to −1.

## Campaign clock and startup settings

Verified with [the settings and orders comparisons](qemu-probe.md#campaign-clocks-and-settings).
WinMain at 0x494b50 has no FPO record. The prefix at 0x494b98
builds the profile path at 0x4d8660, using 0x49c430 at 0x494bfd.
The four integer reads at 0x494d67–0x494dc8 request WinDirect,
SingleBuffer, FullScreen and UseSound. The last is a word.

The call at 0x494ed3 passes zero to 0x450de0. Its FPO record covers
2,480 bytes with four parameter bytes. The game calls 0x40c9e0(0)
and 0x49c530(GetTickCount()), trims the backslash at a drive root and
builds the INI path a second time at the pointer in 0x4b95e0. The
adapter checks both paths. The following stores are verified with the
installed file and isolated settings.

| Siege.ini value | Instruction | Storage |
|---|---|---|
| UseSound | 0x494dc8 | word 0x4d85a0, set to zero for the silent opening |
| gamespeed | 0x450e8a | word 0x507478, including the bit patterns for −1 and −2 |
| detail | 0x450ea5 | word 0x5474a0 |
| musicvol | 0x450ebf | word 0x507368, low byte copied to 0x5492cf at 0x450fae |
| soundvol | 0x450edc | word 0x54749c, low byte copied to 0x5492d2 at 0x450fcf |
| mixrate | 0x450ef9 | dword 0x507470 |
| mixtype | 0x450f18 | dword 0x547498 |
| brightness | 0x450f31 | word 0x5474b0 |
| depth | 0x450f4a | dword 0x50748c |
| res | 0x450f62 | dword 0x5474a4 |
| name | 0x450f8c | string at 0x507370 with case preserved, capacity 256 including NUL |

**Verified opening.** In the supplied installation 0x407ee0 calls
0x4783f0 with data.dat and 5. Neither a resource of that name nor a
loose archive exists. With both imports reporting absence, 0x4aebe4
remains zero. At 0x451026 the game waits 500 ms. At 0x45107f and
0x45108e it loads the two [networks](data-formats.md#startup-neural-network-tables).
The clock difference from the previous entry at 0x4510b5 was exactly
500 ms. All other common bytes of the G1 menu trace agreed. This
wait precedes the first text load and occurs once per launch.

At 0x450fa7 the word at 0x70db34 becomes 1. The only other identified
stores are the map loads at 0x402e2d and 0x402ef6. The mission clear
leaves this word alone. At 0x475510–0x47552c the menu adds one and
formats GFX\pal%d.col. On first launch the game therefore opens
PAL2.COL. It writes 256 four-byte entries at 0x5927b0, then calls
0x494160 at 0x475578. The conversion at 0x497fa0 writes 256 RGB565
words in place and clears the last 512 bytes. The separate
0x4970f0(1) call at 0x475582 reads PAL1.COL for drawing. Checking
the displayed cursor alone cannot distinguish the first read.
FPO gives 1,104 bytes and no arguments for 0x4752b0, 16/4 for
0x494160, 176/8 for 0x497fa0 and 320/4 for 0x4970f0.

**Unknown.** Drivers, registry checks, native INI parsing and actual
wait duration on Windows are outside these controlled observations.

At 0x40f9da–0x40f9e1 the game copies the incoming speed to 0x80315e.
In the single-player branch, 0x40fa09 sets the step dword at 0x4afbe0
to 3. The stores at 0x40fa2b and 0x40fa31 replace both speed words
with 1. The six tested inputs from −2 through 3 agree after this
sequence. At 0x40fa37–0x40fa4d, detail 1 clears the animation word
at 0x71b5f8. Detail 2 and 3 leave it at the value from 0x507490.

Keep the CRT state initialized by 0x49c530 separate from the table
cursors. The GetTickCount call at 0x415586 and time at 0x415590 feed
the wrapped sum at 0x834f84. Its low twelve bits survive and the
initial cursor indices use the low ten bits. The profile with
tick 0xffffff78 and epoch zero distinguishes these masks even when
the two cursors start at the expected index. The comparisons hold
the scheduler at 50 ms and observe its own advancing time separately.

## Alternate G13 placement cycle

Verified at 0x404a00–0x404aa0 within 0x403350 (FPO size 6,640,
516 local bytes, four parameter bytes). The alternate G13 PAStart
requests five type 15 units for AI 1 on map 10. The corresponding
entry in Missions.ini requests none. The placement rolls in the
[setup loop](#campaign-clock-and-startup-settings) at ESP+0x28 and
ESP+0xe4 are in 3–6 and 1–4 respectively. They change which cells
the search visits. The two masks at 0x404a11 and 0x404a14 keep
EBX and ESI in 0–63.

For each candidate, 0x404a1e forms 128 × EBX + ESI. Reads at
0x404a25 and 0x404a2d use displacements 0x835a7e and 0x6d40ae,
which include the offset 128 × 15 + 14. The center must be land 1
with a zero occupancy byte. The remaining four comparisons at
0x404a35–0x404a53 require both adjacent columns and rows to have
land 1. A rejection increments EBX by two and ESI by one, masks
both by 63 and jumps back to 0x404a1e. There is no intervening
call, memory write or random draw. After 64 rejections the same
pair necessarily recurs.

At tick 0x12345678 and epoch 0x347a1dca the rolls are (3, 3).
The first three units find sites on attempts 40, 62 and 62.
The fourth search starts at (46, 3). Its one candidate with
center land 1, (38, 63), has byte 129 in the preceding column and
0 in the preceding row. It is rejected. The remaining 63 centers
are zero. At tick 0x12345679 the second roll is four and the
attempt counts are 18, 61, 62, 61 and 1. The fifth unit reaches
0x404aa0 and setup continues. See the [complete roll comparison](qemu-probe.md#alternate-campaign-and-placement)
for all 16 pairs. Their frequency under a physical Windows clock
is unknown.

## Terrain reads in varied campaigns

Verified by [the varied order replays](qemu-probe.md#orders-with-varied-settings).
The first two lines extend the [signed projectile reads](#missed-shots-west-of-the-map).
The others use [pixel coordinates in kept orders](#extended-campaign-orders).

| Mission and input variant | First differing iteration | Original instruction and storage |
|---|---:|---|
| G6, 8 | 424 | 0x42a6f7 reads 0x834a1e, the third byte of team balance 7. Frames 425–427 also read 0x83499e and 0x83491e inside the options thumbnail. |
| G6, 10 | 439 | 0x42a6f7 reads 0x834a10 in balance 4. |
| G9, 9 | 4,349 | 0x4241c2 uses (268, 2444) six times and reads aircraft byte 0x83e27c. |
| G13, 10 | 3,581 | 0x4241c2 uses (1036, 3596) and reads 0x8566fc. |
| B4, 14 | 2,613 | 0x42a6f7 reads 0x834a28, byte eight of the sent message. |
| B4, 66 | 2,429 | 0x4241c2 uses (2188, 2700) and reads 0x87a37c. |

The frame-based routine at 0x42a140 has no FPO entry. At 0x42a6ee
and 0x42a6f1 both 16.16 coordinates are shifted right arithmetically
by 21. The first result is shifted left by seven. The load into BL
uses their sum plus 0x8352f0. The comparison with 4 at 0x42a6fe can
therefore branch on a byte of a team balance written at 0x403930
or any of the 12,288 thumbnail bytes written by 0x41c958. The
thumbnail begins at 0x8319f0. The eight balances start at 0x834a00.
Read live state and extract the addressed little-endian byte.

In `B4-message` the shot at slot 5 reaches offset 5,200 in the shot
array on frames 2,613 and 2,614. Both loads from 0x834a28 returned
zero. The FPO entry 0x465540 (1,008 bytes, no arguments) copies
the string at 0x4e0d88 into 0x834a20 through its first NUL at
0x465744–0x465772. The bytes after the terminator retain earlier
values. `terrain_byte` reads the live message. A separate observer
recorded 105 out-of-grid reads and left all 752,267,403 regular
trace bytes unchanged. In `B4-gap` the extra address check left all
708,155,823 bytes unchanged.

0x4241b7–0x4241c0 sign-extends both pixel arguments and computes
128 × X + Y. The byte at 0x83e27c belongs to the 16,384 aircraft
cells starting at 0x83a4d0. A value of 1 reaches the second test at
0x4241cd. For the command words at 0x8564f0, 0x435ee9 clears EAX,
0x435eed–0x435ef7 clears 1,024 dwords and 0x44b1a8 stores a zero
word. This applies to the single-player path. The B4 gap is between
the eight dwords beginning at 0x87a330 (0x44806c) and the twenty
beginning at 0x87a3a0 (0x40f729). The observed byte was zero.
The zero value throughout that unused gap is inferred from the
zero-filled section and the absence of identified writers.

For G6 variant 8, G9 variant 9, G13 and B4 the extra address
recorders were removed and the ordinary output was compared again.
The byte streams agreed in full. Addresses outside the mapped
regions still report the original instruction.

## Burning figures at the east edge

Verified with [G13-metal](qemu-probe.md#orders-with-varied-settings).
With settings row 3, drag from (533, 18) through (420, 80) to
(527, 188), releasing at frame 25. At frame 26, object slot 9,
type 37, is at (4092, 636). The FPO entry 0x45eea0 has 480 bytes
and a four-byte argument. The shifts at 0x45ef48 and 0x45ef68
convert 16.16 coordinates to cells. The routine adds the integer
part of the movement on each axis, then shifts the first sum left
by seven at 0x45ef6f. The comparison at 0x45ef72 reads byte 16,401
relative to 0x8352f0. The grid contains 16,384 bytes.

0x411ed2 and 0x411ee6 store the METAL3.BIM address at 0x839300.
The probe read 0xaf at 0x839301 from the address 0x028dafa0. This
selects the terminal animation at 0x45f055. The comparison with 1
also matters to the ore routine at 0x46f23d. The flag addresses
at 0x839310–0x83932f are written by 0x4110ea–0x411168. Before loading,
all nine dwords were zero in the editor reference. After loading,
`terrain_byte` uses the bank's controlled allocation address. Native heap addresses are unknown. An observer replayed
the displaced comparison and returned to 0x45ef7a. All 337,541,887
bytes of the ordinary 120-frame trace were unchanged.

## Vent coordinates after an empty selection

Verified in [G14-vent](qemu-probe.md#orders-with-varied-settings)
with the alternate text, settings row 0 and camera (108, 13).
Hold Shift while dragging from (141, 64) at frame 4,107 through
(300, 180) to (587, 370). Release at frame 4,112. The selection
has no members. The primary and follow words both hold 2188.

At frame 4,113 the owner comparisons at 0x41f195 and 0x45f470
read from 0x67fe10 + 2188 × 0x6d0 = 0xa237d0. The first site is
in a frame-based panel routine without an FPO entry. The second
is in 0x45f3a0 (2,320 bytes, no stack arguments). The address is
the low half of vent X coordinate 72, and +0xc is coordinate 75.
0x402ae0 (2,160 bytes, one dword argument) fills 100 entries with
−1 at 0x4030d2–0x4030f6. The scan at 0x40312f–0x40317c finds two
vents in this map. Both sampled words were 0xffff. The owner differs
from local team 1, so the game skips the activity test.

For a controlled matching owner and nonzero activity the weapon
stores at +0x94, +0x92 and +0x96 reach the Y table starting at
0xa23840. The [input comparison](qemu-probe.md#shots-and-indoor-selection)
checks both halves of the dwords. Separate observers recorded 218
owner comparisons through frame 4,224 and replayed each displaced
instruction. All 978,761,505 ordinary trace bytes matched the
unobserved run.

## Opening device sequence

Verified by [seven sound-enabled openings](qemu-probe.md#opening-audio)
using controlled timeSetEvent and waveOut positions. The rate
and format come from 0x507470 and 0x547498. 0x486e9c installs a
125 ms timer whose callback is 0x4864f7. 0x486eed kills it.

* 0x450fae and 0x450fcf install the low bytes of the two volumes
  at 0x5492cf and 0x5492d2. The first device at 0x4510a8 closes
  before a callback in the scripted launch.
* 0x40e63f closes that device and 0x40e652 clears the music level.
  0x40e6b2 opens the intro device, 0x40e6c4 sets the ramp and
  0x40e6d2 writes the level directly before play at 0x40e6e2.
  0x489747 initializes the music level to 128. The effect level
  retains the selected value. Resetting it produced 128 in place
  of 64 on the first timer. The fade continues across the wait
  and the 0x46fbc0 stop.
* 0x451246 and 0x451284 both request a device. Both can be
  replaced before the next timer. Preserve the remaining tick
  across the change. The title load at 0x451342 leaves the
  tracker stopped. 0x45146a starts the menu sequence with
  `STATS.XM` and the click sample used by the menu.
* The portable state is in `source/core/music_playback.cpp`.
  `source/sdl3/front_audio.hpp` performs the device changes for
  the SDL window and the scripted comparison. The observed
  callback counts apply to the documented clock. Native callback
  delivery and driver buffering remain unknown.

## Single-player setup before the deal

Verified from the [opening through the first mission](qemu-probe.md#one-guest-from-opening-to-mission).
0x450fb4 initializes 0x507358 to four. The unconditional call at
0x45128c enters 0x40b8d0 (FPO 336 bytes, no arguments). Its stores
at 0x40b8d6 and 0x40b8dd set 0x803c40 and 0x4e7350 to one. Those at
0x40b8ef and 0x40b901 set 0x834f88 and 0x507358 to **two**.
0x40fbcb–0x40fbd1 copies the team count before the deal at 0x41582e.
The map supplies a later count at 0x403d56.

Using four at the deal changed byte zero of the first checksum at
0x435fb0. G1 gave 151 in the PE and 110 in the port, B1 gave 86 and
175. Comparing both guest inputs at the checksum isolated 0x70db64
(5 versus 0), 16 bytes of the hand at 0x75ba20 and 0x4afad8 (7 versus
16). The shield path at 0x415f7b–0x415fa0 accounts for the 5. Calling
0x40b8d0 in the direct mission guest and initializing those fields in
`MissionRuntime` resolved all three differences. Focused tests also
exercise deliberately different team counts.

## Graphics allocations through the menu

Verified in the [same guest](qemu-probe.md#one-guest-from-opening-to-mission)
and when [switching slots](qemu-probe.md#loading-another-mission-through-options).
0x407ee0 (128 bytes, no arguments) zeroes 0x4aebe0 at 0x407f41.
0x407ec0(1) consequently leaves 0xa06fd0 clear. Missions request
separate zeroed blocks at 0x407fb4. 0x408034 writes a zero origin
word in 0xa10cb0. Pointers are at 0xa06fe0 and sizes at 0xa0be00.
The 8 MiB arena in focused loading tests exercises another branch.

0x408070 searches by address and subtracts the size at both 0x4080c2
and 0x4080e7. Only the last slot can be popped. 0x408110 clears the
table. The reference GlobalAlloc adapter in `global_graphics.inc`
issues consecutive addresses from 0x02400000 up to 0x03800000 and
restarts after the last live block is freed. This policy is explicit
in the probe. The native Windows addresses remain unknown.

The menu shares this table with the mission. 0x4752b0 (1,104 bytes)
and 0x4757c0 (240 bytes) load and release its banks. Release order is
8, 6, 7, then 0 through 5. The pointer for 6 is cleared. The side
selection loads two BIMs then two palettes at 0x40d3ae–0x40d3e2 and
frees them at 0x40d7ac–0x40d7dc. The opening's 22 allocations are
released by the handoff at 0x45157b. 0x4515ee calls release-all.
During an in-game load, a second close at 0x43fc01 passes zero at
0x4757f2. The search finds the first hole. 0x4080ca calls
`GlobalFree(NULL)` and the two accounting stores still subtract
0x5786 each. Skipping that match or freeing in ascending order
changes the table seen after slot selection.

The first G1 briefing allocates 0x5786, 0x300, 0x4c886 and 0x300
bytes. B1 uses 0x3df30 for the third allocation. The releases of 0,
2 and 3 leave NEWFONT.COL at slot 1. At 0x451650 both sides have
150 slots and 148 live allocations. The bookkeeping total can differ
from the address span because of the two subtractions.

| Mission | Accounting total | Next reference address |
|---|---:|---:|
| G1 | 0x7a4fac | 0x02c495c4 |
| B1 | 0x7b3902 | 0x02c3ac6e |
| G11 | 8,308,202 | 0x02c90c02 |

## Cursor at the first options flip

Verified by [saving and resuming](qemu-probe.md#saving-and-resuming-in-one-guest).
Escape at 0x41c860 reaches 0x43f7f0 (1,184 bytes, no arguments).
0x43f83a and 0x43f869 call 0x494060 (112 bytes, no arguments) before
clearing the back buffer. 0x493f20 (320 bytes, no arguments) checks
the cursor pointer at 0x4c4e70 at 0x493f7e. It still points to the
mission bank. 0x47550b installs the menu cursor later.

With a nonzero pointer, 0x4960f0 (80 bytes, 8 argument bytes) and
0x49a130 (800 bytes, 16 argument bytes) use frame 0x4c4e74 and
position 0x8746f0. 0x49a2b1 saves the covered runs at +0x1a5c before
the call to 0x499e40 (528 bytes, 20 argument bytes). The first
difference was at (320,240) on dialog surface 1. The PE pixel was
4,226 and the port had zero. `MissionOptions::clear` now supplies
the active graphics to `LoadingDisplay::flip`. It uses the same
`Battlefield::draw_cursor` and sprite renderer as a mission frame.

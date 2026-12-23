# Executable survey

This index covers the [pinned 1.00 executable](target-manifest.md),
SHA-256 `efbb2e8c5f612b9b10bbd482763c9247ed4ba1c2b1052269ff9e1a3abea9a5b8`.
Addresses are hexadecimal VAs at the preferred image base. Range ends are
exclusive. FPO pairs give length / stack parameter bytes in decimal. The
labels below are inferred from calls, constants, instructions and imports.
File bytes, import slots and FPO records are verified static facts.
Observations marked **QEMU** use the original code with the listed inputs
and adapters. They do not establish the owner's Windows configuration.

## Reproducing the survey

```sh
python3 -I scripts/fpo_functions.py --csv
python3 -I scripts/pe_info.py gamedata/legion.exe
python3 -I scripts/pe_resources.py gamedata/legion.exe --list RAW
objdump -d --start-address=0x479160 --stop-address=0x47922b gamedata/legion.exe
```

For each CSV row disassemble from its VA to VA + length, including the
prologue. Follow calls and jump targets separately in the gaps. The 1,166
records describe 363,991 of 689,566 code bytes. A missing record is common
in assembly and routines with an EBP frame. For example 0x405e58 and
0x405ee0 are dispatch tables embedded in the code section. Linear decoding
through them gives spurious instructions.

**Verified disassembly starts.** Running the objdump command separately
for all CSV rows with Apple LLVM 17 exposed twelve starts missing from
its single whole-section pass. These are 0x40a220, 0x454690, 0x45fcb0,
0x4626b0, 0x469770, 0x46acf0, 0x46b260, 0x46b610, 0x46ba30, 0x46bcf0,
0x471280 and 0x499c50. For example the linear pass decodes an ADD at
0x46ba2f across the next routine. At 0x46ba30 (16 / 0) the first byte
is C3, an immediate return. At 0x499c50 (224 / 24) the first instruction
loads EAX from ESP + 0x10.

| Inferred ownership | VA range | FPO starts | Sum of FPO lengths |
|---|---|---:|---:|
| IJG JPEG decompressor | 0x479160–0x486221 | 197 | 51,974 |
| Galaxy sound, mixer and module loaders | 0x486294–0x492988 | 17 | 1,214 |
| Microsoft C runtime and compiler helpers | 0x49c330–0x4a93a0 | 293 | 46,931 |

The counts select rows by start. The ranges include internal tables and
alignment. Boundary evidence includes the adjacent DirectPlay and Winsock
jumps, the return at 0x492987 before the WinMM jumps, and the display
routine at 0x49c240 (240 / 12) ending at 0x49c330. The final CRT record
starts at 0x4a92c0 (224 / 8), followed by a DirectDrawCreate jump.

To check an apparent absence of callers, search the entire file for the
four-byte little-endian VA, then examine every E8 and E9 in the virtual
extent of .text. At file offset p the target is p + 0x400c05 + signed
little-endian dword at p+1, modulo 2³². Confirm hits at an instruction
boundary. No hits by either method for 0x41cd20, 0x41cd70, 0x4478e0,
0x447b60 or 0x4519d0. This leaves computed targets and interior entries
unknown.

Run `python3 checks/executable_survey.py gamedata` for the original
heap, x87, window timer and JPEG construction observations. This test
compares the PE against the recorded ABI expectations. It introduces no
Windows or JPEG dependency into the portable core.

## From entry to the mission

| Call site | Destination and evidence |
|---|---|
| 0x49e370 entry | 0x49e3d1 calls heap setup 0x4a20d0. 0x49e41d calls runtime initialization 0x49d7a0. |
| 0x49e482, 0x49e4a1, 0x49e4a8 | GetStartupInfoA, GetModuleHandleA and WinMain 0x494b50. WinMain has no FPO start. Its common exit at 0x494f55 pops 16 bytes. |
| 0x494e72, 0x494f75 | Both class setup paths store window procedure 0x495160 before RegisterClassA at 0x494ea6 and 0x494fca. |
| 0x494ebe, 0x494ed3 | Instance setup 0x494fe0, then 0x450de0(0) on success. The latter has FPO 2480 / 4. |
| 0x450de6–0x450f8c | Seed the two table cursors with zero, seed the CRT with GetTickCount, read Siege.ini settings. |
| 0x451016–0x4511d7 | File setup 0x407ee0, two calls to 0x477c00 for network weights, text load 0x450cb0, opening bitmap via 0x497270, and 0x40e480(999, 0). |
| 0x4511f0, 0x4513a2, 0x4514c7 | The loop marker at 0x4b9710, title 0x40ccd0 and main menu 0x40d910. |
| 0x451646, 0x451656 | Enter 0x41cd90 only if InitGame 0x40f2d0 returns AX zero. Neither 0x41cd90 nor the step 0x416fe0 has an FPO start. |
| 0x45168f | On the branch reaching this compare, word 0x4b95e8 = 123 repeats from 0x4515fb. Other values return to 0x451216. Earlier tests can exit separately. |
| 0x4516fe, 0x451725 | Settings writer 0x451790 and credits05.bmp via 0x497270. |

0x495160 → 0x4052a0 → 0x4052c0 forwards four arguments at 0x495174 and
0x4052b4. FPO entries are 32 / 16, 32 / 16 and 3184 / 16. WM_KEYDOWN
(0x100) reaches 0x405747. WM_KEYUP (0x101) reaches 0x40577d through the
first entry at 0x405ea4. Bits 16–23 of lParam index words and bit 24
chooses the base. Stores at 0x40575f and 0x40576e set 1 at 0x71b3e0 or
0x71b4e0 plus twice the index. 0x405795 and 0x4057a4 clear the same words.

### Three timer paths

1. **Mission clock, verified by check-mission-loop.** At 0x41d0a7 the
   run word 0x6e5a60 must equal one. 0x41d0c7 polls timeGetTime via
   0xac4658. The unsigned elapsed dword at 0x90a284 is divided by 50
   at 0x41d0e4. Polling continues for quotient zero. 0x41d0f7 advances
   baseline 0x92ab24 by 50 times the quotient, preserving the partial
   tick. The catch-up and last calls to 0x416fe0(1) are at 0x41d10d
   and 0x41d167. See [step and message order](memory-map.md#mission-loop-and-window-dispatch).
2. **Window command timer.** 0x4950b6 queries timeGetDevCaps. Word
   0x4d85d0 takes 25, or 50 for an unsigned minimum above 25.
   0x4950e7 calls timeBeginPeriod with 1000 divided by that word.
   On success 0x49510e clears the event ID at 0x4d85b4. WM_COMMAND
   (0x111) selects a branch via 0x4057bf and table 0x405ee0. IDs
   0x9c55, 0x9c56 and 0x9c57 call timeSetEvent at 0x405d26, 0x405d90
   and 0x405df7 with respective delays 33, 20 and 16. The callback
   0x450be0 (16 / 20) immediately executes RET 20. 0x406489–0x4064bd
   kills a nonzero event and ends the period. The nearby callback-shaped
   0x41cd70 (32 / 20) tests 0x4b5700 and 0x4af818, clearing 0x4b5700
   only when both were zero. Its use is unknown.
3. **Audio timer.** 0x486a28–0x486a49 clamps a signed parameter to
   10–990 at 0x4c70d4. Both event calls halve it with SHR and store
   their ID at 0xa57464. 0x486d2c supplies callback 0x486294 and sets
   driver string 0x4c7120 (DirectSound). 0x486e9c supplies 0x4864f7
   and sets 0x4c70f8 (Windows Multimedia). The first route resolves
   DSOUND.DLL and DirectSoundCreate at runtime via LoadLibraryA at
   0x486715 and GetProcAddress at 0x486726. 0x486735 saves the result
   at 0xa57494. The setup path invokes it at 0x486b66, with a second
   call site at 0x486798. See [the scripted device comparison](memory-map.md#directsound-selection-and-timer).
   The backend chosen by a particular native installation is unknown.

**QEMU, original-only timer observation.** With the fresh mapped image
from [the probe](qemu-probe.md), call 0x495160 three times with window
0x124, message 0x111, wParam 0x12340000 OR each command ID in ascending
order and lParam zero. Log and return success for timeKillEvent (IAT
0xac4664). Log timeSetEvent (0xac4654), returning successive IDs
0x34, 0x35, 0x36. GetMenu (0xac45f0) returns 0x125 and CheckMenuItem
(0xac45c8) returns zero. The observed kill arguments were 0, 0x34 and
0x35. Each set call used (delay, delay, 0x450be0, 0, 1). All three
menu items were updated each time, with flag 8 on just the selected item.
Each procedure returned zero with the new ID in 0x4d85b4. This exercises
message dispatch with synthetic IDs, without a native menu or clock.

## C runtime and maths

| VA | Inferred interface | Identifying callers or operations |
|---|---|---|
| 0x49c330, 0x49c3a0, 0x49c410, 0x49c430 | fclose, fprintf, fopen, sprintf | Binary and text opens, e.g. 0x451a0e and 0x450cea. Map paths at 0x402c45–0x402d07. |
| 0x49c4a0, 0x49c4e0, 0x49c500 | strncmp, fscanf, stack probe | Bounded compares in 0x402390. Text scan at 0x450d72. Stack probe at 0x402395. |
| 0x49c530, 0x49c540 | srand, rand | 10 / 4 and 42 / 0. State dword 0x4d97f0 begins at 1. [Verified recurrence](memory-map.md#verified-by-qemu). |
| 0x49c570, 0x49c5c0, 0x49c600, 0x49c690 | sscanf, fgetc, fgets, time | AI parsing 0x4042a8, text delimiter 0x450d85, reads 0x404eaa and 0x404ec1, seed source 0x440479. |
| 0x49c670, 0x4a0a20, 0x4a0930 | ctime, localtime, asctime | 0x49c675 and 0x49c682 compose the latter two. Day and month abbreviations are copied into 0x550a68. |
| 0x49c980, 0x49cc70, 0x49d090, 0x49d210 | fread, stat, fwrite, _splitpath | 328 / 16, 923 / 8, 384 / 16, 350 / 20. See 0x40841d, 0x4083da, 0x408466 and 0x46f85b. |
| 0x49d410, 0x49d4c0, 0x49d720, 0x49d7d0 | _strnicmp, strncpy, remove, exit | Bounded case folding, padded copying, DeleteFileA at 0x49d725, fatal JPEG exit at 0x479cc9. |
| 0x49d760, 0x49d900, 0x49da30, 0x49ddf0 | printf, strncat, _strlwr, _strupr | Formatted output on stream 0x4d98a8, bounded append, and in-place ASCII case changes when 0x4d9ee8 is zero. |
| 0x49dcb0, 0x49dd00, 0x49df10 | fputc, _filbuf, _stricmp | See 0x47497f, 0x474dba and 0x4783e0. |
| 0x49dfa0 | bsearch | 164 / 20. Half-count at 0x49dfc3, comparison callback at 0x49dfe4 and 0x49e02e. Called at 0x478904. |
| 0x49e620, 0x49e6c0, 0x49e810 | getenv, overlap-aware byte copy, memset | JPEGMEM lookup 0x47c467. Mixer copies at 0x4863f5 and 0x486409. Clear at 0x4867f5. |
| 0x49e870, 0x49e910, 0x49eac0, 0x49eb70 | fseek, ftell, memcmp, strlen | Sound loader calls at 0x489f0c, 0x489f4b, 0x48a77f and 0x48feff. |
| 0x49ebf0, 0x4a8de0, 0x4a92b0, 0x4a92c0 | _chmod, _strdup, strcpy, strcat | Read and write file attributes. Duplicate allocates strlen + 1 at 0x4a8df0. Copy and append share the loop at 0x4a9321. |

### Heap

0x4a20d0 calls HeapCreate(1, 4096, 0) at 0x4a20d9 and stores the handle
at 0xac2ae4. malloc 0x49d370 (20 / 4) forwards size and 0x4d9ed8 to
0x49d390 (64 / 8). The unsigned comparison at 0x49d396 rejects sizes
above 0xffffffe0. Zero becomes one. 0x49d3d0 invokes HeapAlloc(handle,
0, size) at 0x49d3de. For a failed allocation and nonzero retry flag,
0x4a20b0 calls 0x550a88's handler if present. A nonzero handler result
repeats the attempt. 0x49c970 forces the retry flag to one.

free 0x49d3f0 (24 / 4) skips null and otherwise calls HeapFree(handle,
0, pointer) at 0x49d401. 0x49cad0 delegates to it. calloc 0x49deb0
(82 / 8) uses only the low dword of the product at 0x49deb6, maps a
zero product to one and passes flag 8 to HeapAlloc. realloc 0x49daf0
(111 / 8) uses malloc for a null pointer, free for an existing pointer
and zero size, and HeapReAlloc via IAT 0xac453c for an ordinary resize
at 0x49db38. The game also has a separate GlobalAlloc path in 0x407fa0.

**QEMU, original-only heap observation.** Start at 0x4a20d0 with
HeapCreate returning 0x1111 and log HeapAlloc and HeapFree at IAT
0xac454c and 0xac4548. Return a distinct synthetic pointer for each
allocation, beginning at 0x1a0000 and advancing 0x4000 each call.
Call malloc then free for 0, 8, 0xffffffe0 and 0xffffffe1. The first
three requested 1, 8 and 0xffffffe0 bytes, each followed by a free of
the returned address. The fourth returned zero with no heap calls.
Calling calloc with second argument 16 and first argument 40, 0x10000000
and 0x10000001 requested 640, 1 and 16 zero-filled bytes respectively.
These are observed requests to adapters. No large host allocation was made.

### Floating point and fixed point

0x49cae0 lacks an FPO start. FNSTCW at 0x49cae7 saves the x87 control
word, OR AH, 0x0c sets truncation, FISTP at 0x49caf9 pops a signed
64-bit integer, and FLDCW at 0x49cafc restores the control word. The
result is EDX:EAX. **QEMU** with FNINIT, then control words 0x037f,
0x077f, 0x0b7f and 0x0f7f, returned −2 for −2.75 and 4294967297 for
4294967297.75 in all four cases. FNSTCW after each call matched the
input control word.

The display initialization loop at 0x49776e–0x4977d9 uses FSQRT twice
and FCOS once, with doubles at 0x4aaa70, 0x4aaa78, 0x4aaa80 and
0x4aaa88. For i = 0..255, calls to 0x49cae0 at 0x497790, 0x4977ab and
0x4977ca truncate these values into the object based at EBX.

| Offset | Width | Expression before conversion |
|---|---|---|
| +0x3c | dword | 256 × sqrt(65536 − i²) |
| +0x43c | dword | 4096 × sqrt(i) |
| +0x83c | word | 8 × cos(i × 0.02453125) + 8 |

**QEMU, original-only table observation.** After FNINIT, set EBX to a
zeroed buffer, EBP to zero, ESI to EBX + 0x3c and EDI to EBX + 0x83c.
Run from 0x49776e to just before 0x4977db. All 768 elements matched
the truncated expressions above. SHA-256 of the 2560 bytes starting at
EBX + 0x3c was 3e1711dbedfc93100097987f810c27ec90d36dc5abc41a885c6a81edde8ac2bb.

Game arithmetic includes 16.16 multiply at 0x4463a0 (signed product,
middle 32 bits), divide at 0x4463d0 (SHRD, SAR, IDIV), and the coordinate
distance at 0x429cd0 (larger absolute delta plus a quarter of the smaller).
See [campaign terrain and coordinate tables](data-formats.md#campaign-terrain-and-coordinate-tables--verified-through-0x402fd7)
for the exercised division path.

## JPEG and bitmap paths

The eight direct external entries seen in the JPEG range all originate
in 0x4519d0 (304 / 8). The version and structure-size diagnostics indexed
by 10 and 19 at 0x4aa3e0 point to 0x4c6f40 and 0x4c6dac.

| Caller | Callee | Inferred IJG operation |
|---|---|---|
| 0x4519e1 | 0x479c60 | jpeg_std_error, message table at +0x70 and last index 119 at +0x74 |
| 0x4519f9 | 0x479160 | jpeg_CreateDecompress, version 61 and struct size 0x1d0 checked at 0x47916a and 0x479199 |
| 0x451a1e | 0x479b10 | jpeg_stdio_src using the binary stream opened at 0x451a0e |
| 0x451a2d | 0x4792c0 | jpeg_read_header with second argument 1 |
| 0x451a3a | 0x4796e0 | jpeg_start_decompress |
| 0x451a6e | 0x479890 | jpeg_read_scanlines with row pointer slot 0x4b97c4 and count 1 |
| 0x451acf | 0x479620 | jpeg_finish_decompress |
| 0x451adc | 0x479230 | jpeg_destroy_decompress before fclose at 0x451ae5 |

0x451a76–0x451ab6 multiplies the saved line index by 1920 and copies
exactly 0x780 bytes there in triples. 0x4b97c4 initially points to
0x85e7e0. No installed .jpg or .jpeg file was found, and ordinary
reachability of 0x4519d0 remains unknown.

**QEMU, original-only create and destroy.** With the above heap adapters
and an empty initial CRT environment, store the result of 0x479c60(err)
in the first dword of cinfo. Call 0x479160(cinfo, 61, 0x1d0). It made
two allocations, 0x50 then 0x6b0 bytes with flags zero. The first six
dwords became (err, first allocation, 0, 1, 200, 0). 0x479230(cinfo)
freed the second allocation then the first and left (err, 0, 0, 1, 0, 0).
No JPEG pixels were decoded in this test.

Installed bitmap display uses 0x497270 (32 / 4), which takes ECX from
0x4d8a24 and calls 0x49ab20 (368 / 4). Callers include 0x451145 for
opnauto.bmp, 0x41d50c, 0x41d564, 0x41d5bc and 0x41d614 for credits
01–04 and 0x451725 for credits05. The loader snapshots the pixel pointer
0x4d7dc8, reads 54 bytes into 0x5509a0, then reads B, G and R one byte
at a time. EBP starts at 307200 and drops by 640 after each row while
positive. The signed bounds at 0x49ac44–0x49ac4e permit stores only
for 0 ≤ EBP + x < 307200. Thus file row 0 is consumed without stores,
row 1 goes to display row 479 and the final row goes to row 1. Display
row zero retains its previous contents.

**QEMU and `check-assets`.** Set up the display format
as in checks/assets.s with 0x4d7dc8 pointing to 640 × 480 words filled
with 0xa5a5. Call 0x497270 with each of the six filename pointers
(0x4b9724, 0x4b8080, 0x4b806c, 0x4b8058, 0x4b8044, 0x4b968c).
Return a fully buffered stream from fopen with pointers at +0 and +8,
remaining bytes at +4, flag 0x105 at +12 and buffer size at +24.
Keep the original fread and stub fclose. Every header and all 307200
RGB565 words matched the row order above, including the unchanged first
row. The reader consumed 921654 bytes each time, leaving two unused
bytes in credits04.bmp. SHA-256 of the opening surface in little-endian
word order was 6692bafcdbea7f412f846c50266cfe5f61bcd0591b58b0eda5a6fb8abd7e4502.

With byte 0x507360 set to 0x44, failing the first open triggered a
second open at 0x49ab6f of the string at 0x5509d8. Its bytes began
44 5c 5c followed by the initial name. The successful retry produced
identical pixels. Failing both opens preserved all 0xa5a5 words.
EAX was zero in all cases, including success.

## Galaxy and socket code

The game diagnostics at 0x4c4924 and 0x4d89e4 name Galaxy. The sequence
from 0x46f515 enters initialization 0x486679. 0x46f608 calls output setup
0x486a1f. 0x486eda shuts output down. Module loader 0x48ff5e is called
at 0x46f937 or 0x46f9ac. 0x490106 uses the 17-byte Extended Module
signature at 0x4d7d24. 0x490119 calls XM reader 0x48bdd4 on a match.
Decode that address directly. It lacks an FPO start and the preceding
table disrupts linear decoding. Its first three instructions save EBP,
establish the frame and reserve 0x334 bytes. Other useful entries
are 0x489648 for start, 0x4897c1 for stop, 0x489696 for the order request,
0x489d51 for a volume ramp, 0x489a5b for effects playback, and 0x490196
for sample loading from 0x46fad3 or 0x46fb5b. See [the audio probes](qemu-probe.md)
for the covered module, tracker, wave and mixer paths.

0x479150 and 0x479156 jump through 0xac43f0 and 0xac43f4 (DPLAYX
ordinals 1 and 9). Both callers, 0x40b45d and 0x40b365, lie in 0x40b320
(1456 / 20). Immediately after JPEG are 19 six-byte indirect jumps to
WSOCK32. Names below are inferred from arguments and use. The ordinal,
IAT and call site identify each independently of the suggested name.

| Jump VA | IAT slot | Ordinal | Inferred label | Example call |
|---|---|---:|---|---|
| 0x486222 | 0xac46e0 | 116 | WSACleanup | 0x449242 |
| 0x486228 | 0xac46dc | 3 | closesocket | 0x44975b |
| 0x48622e | 0xac46d8 | 16 | recv | 0x447846 |
| 0x486234 | 0xac46d4 | 19 | send | 0x4477e1 |
| 0x48623a | 0xac46d0 | 115 | WSAStartup | 0x4491a6 |
| 0x486240 | 0xac46cc | 4 | connect | 0x447707 |
| 0x486246 | 0xac46c8 | 52 | gethostbyname | 0x447652 |
| 0x48624c | 0xac46c4 | 9 | htons | 0x449575 |
| 0x486252 | 0xac46a4 | 23 | socket | 0x4492ee |
| 0x486258 | 0xac4698 | 13 | listen | 0x449728 |
| 0x48625e | 0xac46a8 | 2 | bind | 0x4495a9 |
| 0x486264 | 0xac469c | 8 | htonl | 0x449581 |
| 0x48626a | 0xac46b8 | 10 | inet_addr | 0x4493e3 |
| 0x486270 | 0xac46a0 | 21 | setsockopt | 0x44938a |
| 0x486276 | 0xac46c0 | 12 | ioctlsocket | 0x449356 |
| 0x48627c | 0xac46b4 | 1 | accept | 0x4498aa |
| 0x486282 | 0xac46ac | 20 | sendto | 0x449aa3 |
| 0x486288 | 0xac46b0 | 111 | WSAGetLastError | 0x449dff |
| 0x48628e | 0xac46bc | 17 | recvfrom | 0x449de0 |

Direct callers group into FPO starts 0x447360, 0x4475f0, 0x4477b0,
0x447830 and 0x449180, 0x449210, 0x4492e0, 0x449750, 0x449800,
0x4499d0, 0x449d80. The second group includes two socket creations,
two binds and a listen in 0x4492e0 (1136 / 8). Diagnostics at 0x4b8c0c
and 0x4b8cd0 distinguish TCP and datagram operations. Protocol behavior
is unknown. No network connections were made.

## Global table index

The initialized portion of .data is 0x4ac000–0x4da800. Subtract
0x402400 to obtain a file offset there. Beyond that point the virtual
tail starts zero-filled. For sprite banks the listed addresses hold
32-bit pointers. Dynamic images live at the referenced addresses.

| VA | Layout and evidence |
|---|---|
| 0x773450, 0x8352f0, 0x67bd90, 0x84a500 | MAPT words, MAPL and MAPO bytes, MAPOVL words. The 128 × 128 grids use x × 128 + y. |
| 0x6df710, 0x6e5c50, 0x6e4e80 | MAPCX and MAPCY words, MAPCT bytes. Each has 3000 entries. 0x402d85 takes the initial count from MAPCX's last word. [File sizes and order](data-formats.md). |
| 0x4bb7b8, 0x4c0858, 0x4c1730 | Building, unit and effect defaults. Respectively 40 × 516, 50 × 76, 45 × 32 bytes. See 0x402390. |
| 0x67fe10, 0x805df0 | 180 unit rows of 0x6d0 and 800 building rows of 0xe0. Signed inclusive high indices at 0x6e5b38 and 0x83a402. See the clears from 0x40fbff. |
| 0x71b600 | 220 object rows of 0x410. High index at 0x804310. The search at 0x429e25 stops before 0x74f6d0 after 205 entries. Type 27 uses the exclusive bound 0x7533c0 at 0x429e08. |
| 0x5bbd40, 0x5bdbf0 | Seven 32-byte team records and a 6867 × 100-byte pool. 0x467e90 sets the head at 0x665680. |
| 0x803c40, 0x834f88, 0x668ccc | Player count, team bound and local player. See [team initialization](memory-map.md#team-initialization). |
| 0x9e6e60, 0x78b770 | Player and team names in rows of 32 and 128 bytes respectively. The loop at 0x415ea3 handles eight team rows. |
| 0x6df140, 0x834a00 | Eight side words and eight balance dwords. Displayed balance at 0x6ccad8 is separate. |
| 0x4afa58, 0x75ba20 | 64 deck words and eight hands of eight words. 0x4156af fills the hands with −1. |
| 0x859520, 0x719fa0, 0x668ce0, 0x6724a4 | Tile bank, panel, shadow and card panel. |
| 0x763370, 0x839310, 0x70e360, 0x71669c | Fog, eight flag pointers, overlay pointer table and gun animation. |
| 0x7733a0, 0x83a340 | Interface banks used for bars and identification icons. |
| 0x4d8a24, 0x4d7dc8 | Display object pointer and current pixel pointer. |
| 0x4d7dd4, 0x4d7dd8, 0x4d7ddc | 0x492b70 sets these to 0xa580c0, 0xa660c8 and 0xa740d0. Eight-byte header then 2048 × 28-byte commands per buffer. 0x492ba0 swaps first and third. |
| 0x592bb0, 0x85ef60 | 50 controls of 960 bytes at 0x4752b0. 1024 text rows of 80 bytes at 0x450cb0. |

## Alternate text and missions

**QEMU and `check-language`.** The installed alternate language is reachable
from the main menu. The selector is a dword at 0x4b9608 initially zero.
0x40d919 clears ESI and 0x40d922 sets EDI to one. After the Escape and
Enter tests, 0x40db5d–0x40db7f checks four nonextended scan words for
nonzero values in the same poll.

| Key | Scan | Word VA |
|---|---|---|
| J | 0x24 | 0x71b428 |
| I | 0x17 | 0x71b40e |
| V | 0x2f | 0x71b43e |
| E | 0x12 | 0x71b404 |

0x40db81 stores EDI to the selector, 0x40db87 reloads text and
0x40db8e calls 0x476160(−1). The next instructions call 0x4757c0 and
jump to 0x40d938 to rebuild the menu. The probe stopped before cleanup.
Holding all four keys for a second test repeated the open. Releasing
three left the selector at one and caused no further open.

To reproduce, call startup text load 0x450cb0, clear controls via
0x475740 and set one control's first two words to type 3, ID 10. For
each of the 16 subsets send all four current states through 0x495160,
using messages 0x100 and 0x101 with the corresponding virtual key and
lParam = (scan << 16) + 1. Execute 0x40d919 up to 0x40d927 and then
0x40db44 up to 0x40db2d or 0x40db96. Return a rewound memory-backed
CRT stream from 0x49c410, selected by its path argument, with flag 0x41
and installed CRLF converted to LF. Keep the original fscanf and fgetc.
Stub fclose. The 15 proper subsets kept 0x4b9608 zero and never reopened
the stream. The full set selected 0x4b9658, set 0x4b9608 to one and
wrote 2 to the control's word at +0x24.

| Selector | Text open in 0x450cb0 | Mission path from the first three builders |
|---|---|---|
| 0 | 0x450cea, DATA\gametext.txt | Missions.ini |
| 1 | 0x450d08, DATA\jivtext.txt | jivmis.ini |
| 2 | 0x450d26, DATA\fretext.txt | fremis.ini |
| 3 | 0x450d44, DATA\spmtext.txt | spmmis.ini |
| 4 tested | No open | Missions.ini |

The files for modes 2 and 3 are absent from this installation. A null
stream goes to the error call at 0x450d57. Only modes 0 and 1 have been
observed loading text. The menu store is the only direct assignment to
0x4b9608 found in the disassembly.

0x450cbc–0x450cd3 overwrites only the first 11 bytes of each row with
TextError! and a terminator. 0x450d72 and 0x450dbe scan to LF and
0x450d85 consumes a byte. The copy includes the terminating zero.
GameText.txt has 434 rows, maximum length 42, and Jivtext.txt has 430,
maximum length 65. These are the observed SHA-256 values of the full
81,920-byte table.

| Input sequence | Table SHA-256 |
|---|---|
| GameText from fresh image | a611ffe8d94cb2b362f3c3db3986e4b02514f86760524e51eb305e38e61474ea |
| Then Jivtext, once or twice | fc5273371734fe9a65fa4bb5bce0128eb8e2272036134ba2a3ec07181d917446 |

Building Jivtext in fresh storage would change 31 trailing bytes across
12 rows, beginning at zero-based row 14, offset 11. The menu also
changes the rows used for its labels at 0x4758b0. After choosing a
side with J-I-V-E active, the 81,920 bytes have SHA-256
`91e2be823fe79d99fd20a0652990a9bc4a1aa65d58102475b2c5688f96008dd4`.
Keep this table when continuing from the menu.

**QEMU path selection.** For selector values 0–4, have GetCurrentDirectoryA
at 0xac4518 supply a drive root (C followed by a colon and a backslash).
Run the prefixes below on separate stacks or restore ESP at each stop.
The path builders remove the root's trailing slash, then append the data
directory and selected name. All three select the same file for a given
mode. A fourth site in the mission routine always selected Missions.ini,
including in mode 1.

| Entry | First selector read | Stop before | Destination |
|---|---|---|---|
| 0x402ae0(1) | 0x402b2b | 0x402b9a | pointer at 0x4addbc |
| 0x403350(1) | 0x4033d0 | 0x403433 | 0x4ae804 |
| 0x404f30() | 0x404f77 | 0x404fda | 0x4ae934 |
| 0x41d3d5 | fixed format at 0x41d3f9 | 0x41d40c | pointer at 0x4b5708 |

The installed INI files differ in gameplay keys. Comparing Missions.ini
to jivmis.ini gives GMission 5 HowToWin 2 → 3, GMission 8 Difficulty
6 → 8 and BMission 5 StartCash 0 → 15000. The section named ZMission
17 becomes GMission 17. GMission 14 Brief2 in jivmis.ini has 60 bytes.
0x403003 pushes a capacity of 59 for GetPrivateProfileStringA despite
the 60-byte stride. The profile adapter allows 58 bytes plus NUL.
Other differences affect play. B5 changes difficulty from 5 to 0 and
AIXtraCash from 0 to 1000. B14 moves all four starts from (16, 19)
to (10, 15), changes StartCash from 0 to 15000 and HowToWin from
2 to 3. G13 changes StartCash from 22000 to 15000 and requests five
type 15 units via PAStart. The [alternate campaign comparison](qemu-probe.md#alternate-campaign-and-placement)
follows both opening missions through defeat and retry and exercises
all 30 starts. Six of the sixteen G13 roll pairs repeat a placement
search. Native Windows profile parsing remains unknown.

## RAW resource

**Verified file identity.** The named resource RAW / VFIXMEM / 1033 has
a leaf at file offset 0xd99a8 with RVA 0x6c7d60 and size 4679. Mapping
via .rsrc gives file offset 0xdb560. SHA-256 of that slice is
`0122e27551dad47671d86ab0de0b2052bdaf6d5ca1c85268a1d1c422d5827c9b`.
It starts with MZ, has LE at +0x80 and contains VFIXMEM_DDB at +1428
and a non-swapping memory allocation device description at +4625.

**Inferred role.** 0x447920 (576 / 0) tries a VFIXMEM.VXD device handle
at 0x447958. Its fallback pushes RAW and VFIXMEM from 0x4b8b0c and
0x4b8b04 before FindResourceA at 0x44798e. SizeofResource, LoadResource
and LockResource follow at 0x4479aa, 0x4479b7 and 0x4479c0. It gets
the Windows directory at 0x4479ea, writes the resource at 0x447ac4,
compares the byte count at 0x447af9 and retries the device at 0x447b20.
The handle lives at 0x4b8af0. The FastFile initialization path at
0x4784be requests the separate numeric resource type 10.

The device callers 0x4478e0 and 0x447b60 convert between bytes and
4096-byte pages by shifting left 12 or rounding up before the request.
The release routine 0x447bc0 is called at 0x407f70 when 0x4aebe0 equals
one. Startup clears that flag at 0x407f41. Actual native use is unknown.
No driver was installed or executed for this survey.

## gene.gp

**Verified file bytes, unknown consumer.** DATA/gene.gp is 20 bytes,
SHA-256 `5417759e2869c8f76f19d040351c5f3645b367aec5d06364db8aa92e0a9b5702`.
It contains the ASCII line ADD r123 r234 followed by END, both CRLF
terminated. A case-insensitive byte scan across legion.exe for ASCII
and UTF-16LE forms found no gene.gp, .gp, r123, r234 or NUL-terminated
END. The three ASCII matches for gene occur in VA_GENERATE at 0x4af734
and two General Exception Raised diagnostics at 0x4b6880 and 0x4d88fc.
A second search across all 84 installed files with extensions .txt,
.ini, .ai, .gp, .dat, .bin, .exe and .dll found no case-insensitive
ASCII gene.gp or *.gp reference. Only gene.gp itself contained r123
or r234. A generated path or an external tool could still consume the
file. No parser entry point or gameplay effect is established by these
bytes.

# Target manifest

The original this project matches: *7th Legion* (developer Vision Software per
the version resource, 1997), executable version 1.00, as shipped
by GOG (installer 2.0.0.5). Every address, record layout and expected result
in this repository refers to the executable below. Recorded 2026-12-09 from
the installer; static facts only (no runtime observation yet).

## Source

| Item | Value |
|---|---|
| Installer | `workspace/setup_7th_legion_2.0.0.5.exe` (GOG, Inno Setup data 5.5.0, language "GOGCustom: English"; no GOG game ID in the installer) |
| Installer SHA-256 | `d68dc6235df06113e76735d8d3245ce3ba300f4b93741313e14be741e32afc55` |
| Extracted with | `innoextract -d gamedata workspace/setup_7th_legion_2.0.0.5.exe` (nothing run) |
| Installation used | `gamedata/` (git-ignored) |

## Executable

| Item | Value | Confidence |
|---|---|---|
| File | `legion.exe`, 1,006,592 bytes | verified |
| SHA-256 | `efbb2e8c5f612b9b10bbd482763c9247ed4ba1c2b1052269ff9e1a3abea9a5b8` | verified |
| Version resource | FileVersion/ProductVersion 1.00, "Vision Software", © 1995-97 | verified |
| Readme | "7th Legion Version 1.0", 1 September 1997 | verified |
| Link time stamp | `0x340a0494` = 1997-08-31 23:56:04 UTC | verified |
| Compiler | Microsoft Visual C++ (linker 4.20, so probably 4.2; **inferred**), C runtime **linked statically** ("Microsoft Visual C++ Runtime Library") | verified |
| Language | C: no C++ RTTI, vtables or `_purecall` found (**inferred**) | inferred |
| Debug data | CodeView NB10 pointing to `C:\MSDEV\siege\WinRel\legion.pdb` (not shipped); **1,166 FPO records** (function start, length, locals, parameters, prologue, saved registers) covering 363,991 of 689,566 code bytes; small COFF header. The project's working name was "Siege" (`Siege.ini`). | verified |
| Machine / subsystem | i386, PE32, Windows GUI | verified |
| Image base / entry | `0x400000` / VA `0x49e370` | verified |
| Image size | `0x6de000`; relocations present | verified |
| Settings | `Siege.ini` next to the executable (`[debug]` and `[options]`, see below) | verified |
| Saves | `data\save%d.sav` | verified (strings) |

Whether GOG changed `legion.exe` is **unknown**; its time stamp matches the
1.0 readme. A retail copy would settle it.

Addresses are virtual addresses unless marked RVA or file offset.
`python3 -I scripts/pe_info.py gamedata/legion.exe` prints sections and
imports with their address table slots; `python3 -I
scripts/fpo_functions.py` lists the FPO function table.

### Sections

| Name | VA | VirtualSize | Raw offset | Raw size | Note |
|---|---|---|---|---|---|
| `.text` | `0x401000` | `0xa859e` | `0x400` | `0xa8600` | about 674 KiB of code |
| `.rdata` | `0x4aa000` | `0x1008` | `0xa8a00` | `0x1200` | debug directory |
| `.data` | `0x4ac000` | `0x617b00` | `0xa9c00` | `0x2e800` | **6.1 MiB of globals** (186 KiB initialised): large static tables |
| `.idata` | `0xac4000` | `0x1266` | `0xd8400` | `0x1400` | |
| `.rsrc` | `0xac6000` | `0x2fa8` | `0xd9800` | `0x3000` | 5 icons, 1 dialog, 1 `RAW` resource (4,679 bytes), version |
| `.reloc` | `0xac9000` | `0x14672` | `0xdc800` | `0x14800` | |

### Imports and what they imply

| DLL | Count | Notable | Implies |
|---|---|---|---|
| `DDRAW.dll` | 1 | `DirectDrawCreate` | Display (8-bit, fullscreen or windowed per `Siege.ini`); SciTech WinDirect is an alternative (`WinDirect=0`, loaded at run time) |
| `WINMM.dll` | 18 | `waveOut*`, `timeSetEvent`, `timeGetTime`, `mmio*`, `mciSendCommandA` | The mixer queries `waveOut` and resolves `DSOUND.DLL` and `DirectSoundCreate` dynamically at 0x486706 and 0x48671b. See [device selection](memory-map.md#directsound-selection-and-timer). |
| `WSOCK32.dll` | 19 (ordinals) | — | Own TCP networking ("Server bind() TCP to port") |
| `DPLAYX.dll` | 2 (ordinals) | — | DirectPlay as well (serial/modem/IPX?) |
| `KERNEL32.dll` | 97 | heap, file mapping, `TerminateThread`, `SetPriorityClass`, `GetPrivateProfile*`/`WritePrivateProfileStringA` | Static CRT; INI files for settings and missions |
| `USER32.dll` | 39 | `DialogBoxParamA`, `WinHelpA`, menus | One dialog, otherwise own UI |
| `GDI32.dll` | 5 | `BitBlt`, `CreateFontA` | Little GDI drawing |
| `ADVAPI32.dll` | 3 | `GetUserNameA`, registry reads | Player name default |
| `VERSION.dll` | 3 | file version queries | |

Libraries linked into the executable: the **IJG JPEG library** (its error
strings), a **FastTracker 2 XM player** ("Extended Module:"), and the
Microsoft C runtime (so `rand`, `malloc` and the maths functions live inside
`legion.exe` at fixed addresses).

## Data files (`gamedata/`)

| Path | Files | Contents (static observations) |
|---|---|---|
| `Anim/` | 74 (382 MiB) | Cut-scenes: `*.WS1` video, magic `VWS1`, 320×240 (`intro.ws1`: 0x867 = 2,151 frames); each mission's `ANIMnnC`/`ANIMnnG` (Chosen / Good side) with a matching `.XM` soundtrack; `intro`, `CA`/`CB`/`LA`/`LB`, `Tease1–8` |
| `GFX/` | 276 (25 MiB) | `*.BIM` sprite banks (start with a table of 32-bit offsets), `*.COL` palettes (6-bit VGA RGB), `CLOUDS.BMP`, `credits01–05.bmp` |
| `SFX/` | 123 (28 MiB) | 84 `.WAV` effects, 21 `.SMP` samples, 18 `.XM` music modules (`BGM1–18`) |
| `DATA/` | 415 (7.4 MiB) | maps, missions, AI scripts, tables (below) |
| `Manual.pdf`, `readme.txt` | | manual (9.9 MiB), 1.0 readme |

`DATA/`:

- **Maps**, 48 numbered sets (`.000`–`.060`, with gaps), seven files each:
  `MAPT` (32,768 bytes, 128×128 × 2: tiles), `MAPO` and `MAPL` (16,384
  bytes, 128×128 × 1), `MAPOVL` (32,768), `MAPCT` (3,000), `MAPCX` and `MAPCY`
  (6,000 each). Meanings **unknown** beyond the sizes.
- **Missions** in INI text: `Missions.ini` (40 sections: `GMission 1–15` for
  the Good side, `BMission 1–15` for the Chosen, `MMission 1–9`
  multiplayer, one indoor test). Keys: `Map`, `Difficulty`, `Terrain`
  (desert/winter/grassland), `StartCash`, `AIXtraCash`, `AICheatCount`,
  `Brief1..`, `HowToWin`, four start positions, `NumAIs`, `TechLevel`,
  `PVStart`/`PAStart` unit strings.
- `jivmis.ini` and `Jivtext.txt`: the same missions and game text rewritten
  as a joke "jive" dialect (an easter egg the executable can load instead of
  `Missions.ini` / `GameText.txt`).
- **AI scripts** in text: `GMAPSn.AI`, `GMISSn.AI`, `BMAPSn.AI`
  (`bt_base=6b03`, `vt_tank3=3508`, ...: build and unit placements);
  `gene.gp` holds `ADD r123 r234 / END`. No consumer has been identified in this executable.
- Tables: `build.dat`, `depend.dat`, `vdepend.dat`, `stuff.dat`,
  `num*/nuc*.dat`, `exptab.bin` (256 KiB), `tox/toy.bin`,
  `w1ox/w1oy/w2ox/w2oy.bin`, `opnauto.bmp`.
- `GameText.txt`: in-game messages (`Budget Allotment: %dcr Kills:%d`, ...).

File names mix upper and lower case (`MAPT.000`, `Mapt.012`, `Gmiss9.ai`);
the original runs on a case-insensitive file system, so the port must look
files up without regard to case.

### `Siege.ini`

`[debug]`: `WinDirect` (0 DirectX, 1 WinDirect), `FullScreen` (0 window,
1 full, 2 full off-screen), `FullPal`, `SingleBuffer`, `UseSound`,
`humans`, `priority`. `[options]`: `domapanim`, `difficulty`, `gamespeed`,
`detail`, `musicvol`, `soundvol`, `hardness`, `side`, `mixrate` (44000),
`mixtype`, `brightness`, `depth`, `res`, `name`.

## Not part of the original

GOG added: `ddraw.dll` (aqrit's ddwrapper, SHA-256 `2c20a712…7c7a`, with
`aqrit.cfg`, `ddwrapper_readme.html` and its source `ddwrapper_src.7z`),
`gog_7thlegion.sdb` (an application-compatibility shim database),
`goggame.dll`, `GameuxInstallHelper.dll`, icons, and `tmp/`. Runtime
observations of the original should name which DirectDraw was in use.

## Runtime reference

The owner selected static analysis and bare-metal i386 QEMU on 2026-12-19.
There is no Windows machine or VM capture. Run the installed PE at its
preferred base under TCG with the [import adapters](qemu-probe.md).
The [G11 recipe](live-loop-plan.md#reproducing-the-original) gives the
mission, seed, settings, clocks, heap, surface masks and input. These
runs exercise the PE's DirectDraw calls with controlled memory surfaces.
The GOG wrapper, a Windows heap, host display and audio drivers do not
run in this configuration. Their timing and uninitialized bytes remain
unknown. Treat any dependence on those bytes as a limit of the comparison.

See [data formats](data-formats.md), [save slots](save-format.md) and
[executable survey](executable-survey.md). The existence of later patches
is outside the pinned target.

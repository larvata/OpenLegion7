# 7th Legion engine reimplementation

Match `legion.exe` 1.00 (Vision Software, 1997; GOG 2.0.0.5; SHA-256
`efbb2e8c…a9a5b8`, see `docs/target-manifest.md`) and its original data,
including unusual behavior. Load assets from the user's installation. Keep
the installer, game files and raw captures out of the repository.

Read `docs/porting-guide.md` for the method and
`docs/porting-lessons.md` for practices to keep and mistakes to avoid.

## Establish the behavior

- Reproduce the reported action from the same mission, side, save and `Siege.ini` settings when available. Record what changes, when it changes, and what the player sees.
- Use disassembly and original runtime observations to establish expected behavior. Treat decompiled pseudocode as a lead. Record function addresses, decisive instructions or observations, field offsets, reproduction steps, and confidence (`verified`, `inferred`, or `unknown`).
- Use the FPO function table (`scripts/fpo_functions.py`) for function bounds and parameter sizes; label the statically linked libraries (C runtime, libjpeg, XM player) before porting code that calls them.

## Implement the observed path

- Keep game rules, UI state, sound mixing and decoders in portable C++20 under `source/core/`. Keep SDL3 window, presentation, audio device and input in `source/sdl3/`.
- Port the complete original routine chain. Do not ship approximations or hybrids of ported and custom logic; surface a reached, unported call with its original address instead.
- Preserve field widths, signedness, overflow, rounding, update order, and RNG consumption. Trace each relevant side effect through its caller to its consumer.
- Keep the patch scoped to the demonstrated mismatch. Check other callers when the cause is shared.
- Look up game files without regard to case.
- Shared source files are a 1:1 port. Any later improved edition lives only in `source/core/enhanced/` and `source/sdl3/enhanced/`, on its own CMake targets, and reaches shared code only through mode-neutral hooks (`if (g_hook) g_hook->event(...);`, null in the original mode). Describe a new hook before adding it.

## Verify completion

- Compare the original and port from equivalent starting states. Exercise the application's normal entry point and check the first observable result that differed. For a redraw bug, render before and after the action with the same renderer.
- Require the focused differential check to pass, the build script to build without warnings, and the headless regression suite to pass, once those exist (`TASKS.md` 0.5). Verify the core library has no SDL or OS UI dependencies.
- After a probe change, regenerate the references from the original before trusting a comparison. Confirm a new check fails when the implementation is deliberately broken.
- Report what was reproduced, what changed, and what the checks cover. Mark work incomplete if a required check fails or remains unrun. Keep `TASKS.md` truthful.

## Shared workspace

Use one implementation writer at a time. Analysis agents write only assigned reports. Reviewers report findings with paths and evidence. Preserve others' edits. After each finished task, update `TASKS.md` and "Where to continue" in `README.md`. Obtain explicit authorization before committing, pushing, running `git reset --hard`, or running `git clean`.

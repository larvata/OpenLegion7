# Porting lessons

General lessons for reimplementing a 1990s Windows game from its executable,
and what is particular to *7th Legion*. The [porting guide](porting-guide.md)
describes the method step by step.

## Practices to keep

- **Verify each routine against the original before building on it.**
  Bottom-up: assets → data tables → mission start → simulation → live loop →
  HUD and input → front end.
- **Run the original's code headless** in a bare-metal QEMU probe: map the
  executable at its image base, load a real mission, call a routine or run N
  frames, report through port `0xe9`, compare every changed byte and the RNG.
- **Test the tests.** Break the port deliberately and confirm the check
  fails. Regenerate references from the original after any probe change.
- **Port the original routine, never an approximation**; no hybrids of
  ported and custom code.
- **Byte-backed records** at the original offsets, so record copies,
  neighbouring reads and saves just work.
- **A truthful ledger** (`[ ]`, `[~]`, `[x]`, `[deferred]`) and a "Where to
  continue" section updated after every task; one implementation writer at a
  time; owner decisions recorded with dates.
- **Plan the edition boundary on day one**: any improved edition lives only
  in `*/enhanced/` folders and separate build targets, and reaches shared code
  through one-line hooks (`if (g_hook) g_hook->event(...);`).

## Mistakes not to repeat

- Starting in another language and framework and moving later: start in
  C++20, CMake and SDL3.
- Trusting a probe result that came from the probe: serve the real
  allocator; keep stubs out of memory the program uses.
- Hard-coding offsets that worked for one asset; read them from headers and
  test rarely seen screens.
- Testing only through direct calls; exercise the normal entry point too.
- Hiding check failures in release builds; print diagnostics to stderr.
- Assuming the host file system matches Windows: look files up without
  regard to case (this game's names mix cases).

## What is particular to this game

- **Good starting evidence**: FPO debug records give 1,166 function
  boundaries with parameter sizes, and missions and AI are readable text
  files.
- **Self-contained executable**: the C runtime, a JPEG decoder and an XM
  music player are linked in, so the probe runs the original's own `rand`,
  `malloc` and maths, and the music and video decoders can be compared too.
- **Own audio mixer** through `waveOut`: the mixed
  samples are part of the original's output and can be verified.
- **Own video format** (`VWS1`) with separate XM soundtracks: its decoder
  must be recovered from the executable.
- **Networking** over raw TCP sockets as well as DirectPlay: the
  protocol must be read from the code.
- **Battle cards** and the indoor (marines) missions have their own
  rules.

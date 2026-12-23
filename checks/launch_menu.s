.set LAUNCH_MENU,1
.include "front_startup.s"

# These 1056 bytes at the return to 0x4515a7 are the inputs used
# by launch_loop.s. No simulated key, palette or rand result here.
launch_exit:
.include "launch_handoff.inc"
mov trace_cursor,%eax
sub %ebp,%eax
call trace_dword
jmp trace_finish

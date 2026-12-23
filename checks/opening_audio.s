.set OPENING_AUDIO,1
.set TRANSITION_AUDIO,1
.include "front_startup.s"
.set loading_base,base
.include "wave_device.inc"
.include "wave_callbacks.inc"
.include "transition_timer.inc"

# Compare timeSetEvent and timeKillEvent even on devices closed
# before the first callback. At entry to the observer 0x486e9c
# has already set both output cursors and installed the PCM ring.
observe_device:
cmpl $125,8(%esp)
jne failed
cmpl $0x4864f7,16(%esp)
jne failed
pushal
mov $1,%eax
call trace_dword
region 0xa57480,16
region 0x4b95ec,2
region 0x547738,8
region 0x549324,2
region 0x54932c,4
region 0xa57444,4
mov 0xa5746c,%esi
mov 0xa57444,%ecx
call trace_bytes
popal
ret
cancel_timer:
cmpl $1,4(%esp)
jne failed
pushal
xor %eax,%eax
call trace_dword
region 0x180028,4
popal
xor %eax,%eax
ret $4

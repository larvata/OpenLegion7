.code32
loading_base:
cli
cld
fninit
mov $0x3ff000,%esp
jmp start

.set TRANSITION_AUDIO,1
.macro region base, size
mov $\base,%esi
mov $\size,%ecx
call trace_bytes
.endm
.macro go address
mov $\address,%eax
call *%eax
.endm
.org 512
jmp sound_file
.org 608
xor %eax,%eax
ret

start:
call init_sound
movl $(0x100020+sleep-loading_base),0xac4490
movl $(0x100020+set_timer-loading_base),0xac4654
movw $64,0x507368
movw $64,0x54749c
go 0x451418
.ifdef EARLY_EFFECT
# Return from 0x451418 just before Sleep. Change formats while
# the first timer is still pending. No tracker tick has run.
region 0x1d0090,8
pushl 0x1d0094
pushl 0x1d0090
go 0x46f5d0
add $8,%esp
.endif
region 0x54777c,640
go 0x40d5cb
# Keep one of the two Opclick handles audible past the first callback.
# Channel 3, gain 27, 4000 Hz, pan 9.
push $9
push $4000
push $27
push $3
pushl 0x4b95f0
go 0x46f780
add $20,%esp
.ifdef EARLY_EFFECT
push $1
push $120
go 0x489d51
add $8,%esp
.endif
region 0x54777c,640
push $125
call sleep
region 0x54777c,640
.ifdef EARLY_EFFECT
# Start the second click with a nonzero +76 while channel 3 plays.
go 0x40d5cb
region 0x54777c,640
push $875
call sleep
.else
push $0
go 0x46fbc0
add $4,%esp
go 0x46f580
region 0x54777c,640
go 0x451418
region 0x54777c,640
go 0x40d5cb
region 0x54777c,640
push $4000
call sleep
.endif
region 0x54777c,640
jmp trace_finish
sleep:
pushal
mov 36(%esp),%eax
call advance_audio
popal
ret $4
failed:
mov $2,%al
out %al,$0xf4
hlt
.include "wave_device.inc"
.include "wave_callbacks.inc"
.include "transition_timer.inc"
.include "trace_buffer.inc"

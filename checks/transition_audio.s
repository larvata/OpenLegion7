.set MISSION_FLOW,1
.set TRANSITION_AUDIO,1
.include "menu.s"

.set loading_base,base
.include "wave_device.inc"
.include "wave_callbacks.inc"

.include "transition_timer.inc"

# Load BGM3, start the G1 tracker and play part of the first second.
# The real end path continues through movie playback and final credits.
begin_audio:
pushal
call init_sound
region 0x1d0090,16
mov 0x1d0090,%eax
mov %eax,0x507470
mov 0x1d0094,%eax
mov %eax,0x547498
mov 0x1d0098,%eax
mov %ax,0x507368
mov 0x1d009c,%eax
mov %ax,0x54749c
movl $(0x100020+set_timer-base),0xac4654
push $0x1d0060
go 0x46f810
add $4,%esp
movw $1,0x4b95ec
go 0x414c8b
go 0x41cf32
mov $741,%eax
call advance_audio
popal
ret

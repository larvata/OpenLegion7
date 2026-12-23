.include "wave_device.inc"

# At each submission, compare the state left by the game, then sample
# the device every 125 ms during the next 50 ms of playback.
compare_sound:
region 0x4b565c,4
region 0x549288,1
region 0x549285,1
region 0x4c7c19,1
region 0x5492cf,6
region 0x9e3bc0,32
.irp i,0,1,2,3,4,5,6,7
region 0x547795+80*\i,2
region 0x5477c8+80*\i,4
.endr
.ifdef TRANSITION_AUDIO
region 0x54777c,640
mov $50,%eax
jmp advance_audio
.else
mov 0x19032c,%eax
imul $50,%eax
mov 0x180028,%ecx
inc %ecx
imul $125,%ecx,%edx
cmp %edx,%eax
jb 1f
mov %ecx,0x180028
mov 0xa57484,%eax
imul %ecx,%eax
shr $3,%eax
movzwl 0xa5748c,%ecx
imul %ecx,%eax
mov %eax,0x180018
call trace_dword
sub $20,%esp
mov $0x4864f7,%eax
call *%eax
region 0x547738,8
region 0x549324,4
region 0x54932c,4
mov 0xa5746c,%esi
mov 0xa57444,%ecx
call trace_bytes
1: ret
.endif

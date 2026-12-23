# Retain the SEH frame and return through the real caller at 0x45165b.
# Enter immediately after the final submission. Observe each sound
# request at its callee, including the order around WS1 flips.
movl $(0x100020+end_ticks-base),0xac451c
movl $(0x100020+movie_clock-base),0xac4658
movl $(0x100020+cwd-base),0xac4518
movl $(0x100020+next_map-base),0xac4484
movb $'C',0x507360
jump 0x49c690,end_time
jump 0x41cdc5,end_loop
jump 0x4515fb,restart_game
jump 0x451216,front
jump 0x4516fe,exit_game
.ifndef TRANSITION_AUDIO
jump 0x46f810,music_load
jump 0x486eda,wave_close
jump 0x46f5d0,music_open
jump 0x489d51,music_ramp
jump 0x46f7f0,music_play
jump 0x46f800,music_stop
jump 0x46fbc0,music_free
jump 0x46f580,music_close
.endif
region 0x1d0030,40
mov 0x1d0030,%eax
mov %ax,0x5474b4
mov %ax,0x6df142
mov 0x1d0034,%eax
mov %ax,0x8574f8
mov 0x1d0038,%eax
mov %eax,0x9e2d84
mov 0x1d003c,%eax
mov %ax,0x4b95e8
mov 0x1d0040,%eax
mov %ax,0x4b95e4
mov 0x1d0044,%eax
mov %ax,0x835034
mov 0x1d0048,%eax
mov %ax,0x4d85a0
mov %ax,0x4b95ec
mov %eax,0x4c4620
mov 0x1d004c,%eax
mov %eax,0x50748c
mov 0x1d0054,%eax
mov %ax,0x6df142
movl $44000,0x507470
movl $3,0x547498
movw $57,0x507368
movw $73,0x54749c
movw $1,0x803c40
movw $1,0x668ccc
movw $1,0x4aee00
movw $1,0x75ed40
movw $2,0x507488
movl $0x12340005,0x8564ec
movl $0x3b00000,0x66cd44
movl $0x7b7c7d7e,0x4c4e74
mov $0x200000,%edi
mov $0x2c162c16,%eax
mov $153600,%ecx
rep stosl
.ifdef TRANSITION_AUDIO
call begin_audio
.endif
mov $1,%esi
xor %edi,%edi
push $0x451650
ret
end_loop:
push $0x41d217
ret
restart_game:
mov $0x4515fb,%eax
jmp flow_done
front:
mov $0x451216,%eax
jmp flow_done
exit_game:
mov $0x4516fe,%eax
flow_done:
call trace_dword
.irp addr,0x1d0020,0x190304,0x190328,0x8564ec,0x7533c8,0x4b5648,0x4c4e74,0x4c4e70,0x4aede8,0x4b564c,0xa239e0,0x9d6360,0x1d0058
region \addr,4
.endr
.irp addr,0x835034,0x4b95e4,0x4b95e8,0x75ed40,0x71b3e2,0x507488,0x4aee00,0x4b95ec
region \addr,2
.endr
region 0x4df300,40
region 0x4dda68,40
region 0x200000,614400
jmp trace_finish

end_ticks:
mov $0x2468ace0,%eax
ret
end_time:
mov 4(%esp),%ecx
mov $0x347a1dde,%eax
mov %eax,(%ecx)
ret
movie_clock:
.ifdef TRANSITION_AUDIO
cmpl $0,0x1d0058
je 2f
pushal
mov $100,%eax
call advance_audio
popal
2:
.endif
addl $100,0x1d0058
mov 0x1d0058,%eax
cmp $600,%eax
jb 1f
movw $1,0x71b3e2
1: ret
cwd:
mov 8(%esp),%ecx
movl $0x005c3a43,(%ecx)
mov $3,%eax
ret $8
next_map:
push %esi
.irp offset,8,12,20
mov \offset(%esp),%esi
call trace_text
.endr
pop %esi
mov 12(%esp),%eax
call trace_dword
mov 0x1d0050,%eax
ret $16
trace_text:
lodsb
call trace_al
test %al,%al
jnz trace_text
ret

music_load:
mov $0x46f810,%eax
call trace_dword
push %esi
mov 8(%esp),%esi
call trace_text
pop %esi
ret
wave_close:
mov $0x486eda,%eax
call trace_dword
ret
music_close:
mov $0x46f580,%eax
call trace_dword
ret
music_open:
mov $0x46f5d0,%eax
jmp sound_two
music_ramp:
mov $0x489d51,%eax
sound_two:
call trace_dword
mov 4(%esp),%eax
call trace_dword
mov 8(%esp),%eax
call trace_dword
ret
music_play:
mov $0x46f7f0,%eax
jmp sound_one
music_stop:
mov $0x46f800,%eax
jmp sound_one
music_free:
mov $0x46fbc0,%eax
sound_one:
call trace_dword
mov 4(%esp),%eax
call trace_dword
ret

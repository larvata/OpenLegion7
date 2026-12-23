# Run the intact 0x40d910 caller. Feed input on entry to each menu
# update, leaving all drawing, input dispatch and transitions intact.
movl $(0x100020+directory-base),0xac4518
movl $(0x100020+write_ini-base),0xac44f0
movb $'C',0x507360
.ifndef APP_START
movl $0x6c4c754e,0x507370
movl $0x2468,0x4b95f4
.endif
movl 0x1d0030,%eax
mov %eax,%ecx
and $1,%eax
mov %eax,0x4d85d4
shr $1,%ecx
mov %ecx,0x4d85d8
.ifndef APP_START
mov 0x1d0038,%eax
mov %eax,0x507470
mov 0x1d003c,%eax
mov %eax,0x547498
movb $64,0x5492cf
movb $64,0x5492d2
movw $64,0x507368
movw $64,0x54749c
movw $3,0x5474a0
movw $1,0x507478
movw $0,0x4d85a0
.endif
movw $1,0x803c40
jump 0x476aa0,enter_menu
.ifndef OPENING_AUDIO
jump 0x46f780,click
jump 0x46f720,center
.endif
.ifdef APP_START
movl $(0x100020+clock_ms-base),0xac4658
.ifdef OPENING_AUDIO
jump 0x4515e9,boot_return
.else
jump 0x4515a7,boot_return
.endif
jump 0x451766,boot_return
.else
jump 0x46f5d0,device
.endif
region 0x1d0000,12
region 0x1d1000,264
region 0x1d0030,16
mov 0x1d0004,%ecx
shl $4,%ecx
mov $0x1d0100,%esi
call trace_bytes
.ifdef OPENING_AUDIO
region 0x1d0044,4
.endif
.ifdef MISSION_OPTIONS
.include "mission_options.inc"
.else
.ifdef APP_START
call boot_menu
region 0x4b95f8,4
.else
go 0x40d910
call trace_dword
.endif
region 0x1d0010,20
region 0x190304,4
region 0x190328,4
.irp addr,0x4d97f0,0x4b9608,0x4c5894,0x4c5898,0x4c5aac,0x8564ec,0x7533c8,0x507470,0x547498,0x5474a4,0x50748c,0x4c5890,0x1d0028
region \addr,4
.endr
.irp addr,0x5474b4,0x8574f8,0x835034,0x4b95e4,0x4b95e8,0x507368,0x54749c,0x507478,0x5474a0,0x5474b0,0x4c4e78,0x5927a4,0x59f890,0x4c5aa0,0x4c5aa4,0x507474,0x507488
region \addr,2
.endr
region 0x592bb0,48000
region 0x85ef60,81920
region 0x4f7358,65536
region 0x4dc4c8,440
region 0x9d5af0,1024
region 0x4d9a30,2
.ifdef APP_START
region 0x5927b0,1024
.endif
.ifdef LAUNCH_MENU
jmp launch_exit
.endif
jmp trace_finish
.endif
enter_menu:
pushal
.ifdef OPENING_AUDIO
cmpl $0,0x1d0010
je 1f
mov $50,%eax
call advance_audio
1:
.endif
call sample_input
popal
movw 0x8564ec,%ax
push $0x476aa6
ret
center:
incl 0x1d0014
push %esi
push %ecx
lea 12(%esp),%esi
mov $20,%ecx
call trace_bytes
pop %ecx
pop %esi
ret
device:
push %esi
push %ecx
lea 12(%esp),%esi
mov $8,%ecx
call trace_bytes
pop %ecx
pop %esi
ret
directory:
mov 8(%esp),%ecx
movl $0x005c3a43,(%ecx)
mov $3,%eax
ret $8
write_ini:
incl 0x1d0028
push %esi
push %ecx
.irp offset,12,16,20,24
mov \offset(%esp),%esi
1: lodsb
call trace_al
test %al,%al
jnz 1b
.endr
pop %ecx
pop %esi
mov $1,%eax
ret $16
.ifdef APP_START
clock_ms:
.ifdef OPENING_AUDIO
cmpl $0,0x1d0040
je 2f
pushal
mov $100,%eax
call advance_audio
popal
2:
.endif
addl $100,0x1d0040
mov 0x1d0040,%eax
.ifdef OPENING_AUDIO
cmpl $0,0x1d0044
je 1f
cmp 0x1d0044,%eax
.else
cmp $600,%eax
.endif
jb 1f
movw $1,0x71b3e2
1: ret
.endif

.set GAMEPLAY_AUDIO,1
.include "xm.s"

# Reach this point through the G1 audio startup after 0x414cd7.
gameplay:
movb $0,0x180040
movl $1,0x4b5658
mov $0x41cf32,%eax
call *%eax
movl $0,0x180018
movl $0,0x180028
movw $40,0x7168ce
movw $30,0x71693e
movw $1,0x668ccc
movw $1,0x75ba10
movw $0,0x834f88
movl $1,0x6cc850
movw $0,0x6e5b38
movl $1,0x835264
movl $1,0x835268
movl $0x00646552,0x78b7f0
movl $0x006e7553,0x78b870
movb $0xc3,0x417882
mov 0x18a000,%eax
call trace_dword
mov $1,%ecx
call callbacks
event_next:
mov 0x18a004,%esi
mov $20,%ecx
call trace_bytes
mov %esi,0x18a004
mov -20(%esi),%edx
cmp $101,%edx
je no_cash
cmp $100,%edx
je alarm
# Unit zero and a type-zero building at the same coordinates. Clear
# the object slots between actions without resetting the mixer.
movw $-1,0x804310
mov $0x71b600,%edi
xor %eax,%eax
mov $(1040*8/4),%ecx
rep stosl
movw $2,0x67fe10
mov -4(%esi),%ax
mov %ax,0x67fe12
movw $1,0x67fe1c
movl $(500<<16),0x67fe20
mov -8(%esi),%eax
mov %eax,0x680498
movl $2,0x805df0
mov -16(%esi),%eax
mov %eax,0x805e08
shl $21,%eax
mov %eax,0x67fe28
mov -12(%esi),%eax
mov %eax,0x805e0c
shl $21,%eax
mov %eax,0x67fe2c
push $1
push %edx
push $0
mov $0x441ec0,%eax
call *%eax
add $12,%esp
jmp audio_snapshot
no_cash:
# Both price branches and a remote order with no sound.
movw $0,0x4adb30
mov -16(%esi),%edx
mov -12(%esi),%eax
mov %eax,0x7533e0(,%edx,4)
movl $-1,0x834a00(,%edx,4)
push $44
push $40
push %edx
push $0
mov $0x421d40,%eax
call *%eax
add $16,%esp
jmp audio_snapshot
alarm:
mov -16(%esi),%eax
mov %eax,0x773400
mov -12(%esi),%eax
mov %eax,0x7ffee0
mov $0x41781c,%eax
call *%eax
audio_snapshot:
.macro field addr,size
mov $\addr,%esi
mov $\size,%ecx
call trace_bytes
.endm
field 0x773400,4
field 0x7ffee0,4
field 0x4b565c,4
field 0x549288,1
field 0x549285,1
field 0x4c7c19,1
call levels
field 0x9e3bc0,32
.irp i,0,1,2,3,4,5,6,7
field 0x547795+80*\i,2
field 0x5477c8+80*\i,4
.endr
mov $2,%ecx
call callbacks
mov 0xa5746c,%esi
mov 0xa57444,%ecx
call trace_bytes
decl 0x18a000
jnz event_next
jmp trace_finish

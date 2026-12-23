# Inject raw input at PeekMessageA. Return an empty queue.
startup_poll:
mov 0x175400,%eax
inc %eax
mov %eax,0x175400
xor %ecx,%ecx
cmp $8,%eax
setb %cl
mov %ecx,0x507364
mov %eax,%ecx
and $1023,%ecx
sub $100,%ecx
mov %cx,0x4aea3c
mov %eax,%ecx
and $511,%ecx
sub $20,%ecx
mov %cx,0x4aea40
mov %eax,%ecx
shr $5,%ecx
and $1,%ecx
mov %cx,0x4aea44
shr $6,%eax
and $1,%eax
mov %ax,0x4aea48
xor %eax,%eax
ret $20

resume_input:
push %ebp
mov %esp,%ebp
sub $0x160,%esp
mov %fs:0,%eax
mov %eax,-0x10(%ebp)
push %ebx
push %esi
push %edi
mov $1,%eax
mov $0x416a03,%edx
jmp *%edx

.macro sample_input full
movl $(0x100020+startup_poll-loading_base),0xac45fc
movl $0,0x175400
movw $0,0x66cd84
movw $0,0x5474a8
movw $27,0xa133c4
movw $-23,0xa133c6
movw $2,0x71b44c
movw $4,0x71b434
movw $8,0x71b51a
movw $1,0x71b41a
movl $\full,0xaa2244
movw $\full,0x90a280
movw $7,0x4d8574
movl $9,0x4af6c4
mov $0xa5a5a5a5,%eax
dirty 0x6cc940,400
dirty 0x6682e0,40
.irp addr,0x7533c6,0x6df138,0x5bbcda,0x859580,0x7167e0,0x6e5b3a,0x75ed40
mov %ax,\addr
.endr
call resume_input
mov %ax,0x175404
mov $0xe9,%dx
region 0x175400,4
region 0x4af6c4,4
.irp addr,0x668ccc,0x75ba10,0x4d8574,0x754fa0,0x7733a4,0x7733ac,0x66d3f0,0x66d3f2,0x66cd84,0x66d3f4,0x7167de,0x716632,0x803154,0x67fdbc
region \addr,2
.endr
.irp addr,0x6ccb00,0x762f70,0x763170,0x66d420,0x75ed50,0x8040d0,0x6cdf20,0x6ccd00,0x78bb70,0x6e73c0,0x852910,0x803c60
region \addr,512
.endr
region 0x175404,2
region 0x6df3b0,4
.irp addr,0x7533c6,0x6df138,0x5bbcda,0x859580,0x7167e0,0x6e5b3a,0x75ed40
region \addr,2
.endr
region 0xa134e0,16
region 0x6cc940,400
region 0x6682e0,40
region 0x8046e8,4
region 0x507474,2
region 0x4f7358,65536
region 0x4aede8,4
.endm

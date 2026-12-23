.code32
cli
cld
mov $0x3ff000,%esp
.macro dump addr,count
mov $\addr,%esi
mov $\count,%ecx
call trace_bytes
.endm
.macro clear addr,count
mov $\addr,%edi
mov $\count,%ecx
xor %eax,%eax
rep stosb
.endm
movw $2,0x834f88
movw $1,0x803c40
movl $2,0x5bcd74
movw $1,0x716644
movw $1,0x716664
movl $0x5bdbf0+200,0x5bbd40+32+12
movl $0x5bdbf0,0x5bbd40+64+8
movl $0x5bdbf0+100,0x5bbd40+64+12
movl $5,0x805df0+4
movl $5,0x805df0+224+4
movl $5,0x805df0+448+4
movl $9,0x805df0+672+4
movl $13,0x805df0+896+4
movw $2,0x67fe10
movw $1,0x67fe10+5*1744
movw $0,0x4d85a0
dump 0x180000,4
next:
clear 0x4c2350,32
clear 0x671a20,2688
clear 0x773410,38
clear 0x8750c0,16
movw $0,0x8750e0
movw $7,0x875164
movl $0,0x8753c8
movl $1,0x4c4204
mov $0x875170,%edi
mov $150,%ecx
mov $0x12345678,%eax
rep stosl
.irp addr,0x4af798,0x4af79c,0x9e2d80
movl $0,\addr
.endr
movw $0,0x66ccf0
movw $0,0x668910
mov 0x180004,%esi
push %esi
mov $648,%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
movzwl 10(%esi),%eax
mov %eax,0x90a27c
mov 12(%esi),%ax
mov %ax,0x8750d4
movzwl 14(%esi),%eax
mov %eax,0x719fa4
mov 16(%esi),%ax
mov %ax,0x716642
mov %ax,0x716662
mov 18(%esi),%ax
mov %ax,0x5bbd40+64+4
mov 20(%esi),%ax
add %ax,%ax
mov %ax,0x834f94
xorw $2,0x834f94
mov 24(%esi),%eax
mov %eax,0x92ab08
mov 28(%esi),%eax
mov %eax,0x834a08
mov 32(%esi),%eax
mov %eax,0x5bbd40+64+20
mov 36(%esi),%eax
mov %eax,0x5bbd40+32+20
mov 40(%esi),%eax
mov %eax,0x67fe10+0x688
mov $0x75ba40,%edi
mov $5,%ecx
rep movsw
add $38,%esi
mov $0x5bdbf0,%edi
mov $150,%ecx
rep movsl
mov $0x44da70,%eax
call *%eax
.irp addr,0x90a27c,0x8753c8,0x4af798,0x4af79c,0x9e2d80,0x4c4204
dump \addr,4
.endr
.irp addr,0x8750e0,0x875164,0x66ccf0,0x668910
dump \addr,2
.endr
dump 0x8750c0,16
dump 0x875170,600
dump 0x4c2350,32
dump 0x671a20,2688
dump 0x773410,38
dump 0x5bdbf0,600
decl 0x180000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

.code32
cli
cld
mov $0x3ff000,%esp
mov %esp,%ebp
sub $0x200,%esp
.macro dump addr,count
mov $\addr,%esi
mov $\count,%ecx
call trace_bytes
.endm
movl $0xa580c0,0x4d7dd4
movl $0x150000,0x83a340
movl $0x160000,0x6683e0
movw $1,0x668ccc
movw $44,0x7168ce
movw $53,0x71693e
movw $20,0x80315c
movw $15,0x7166a4
dump 0x180000,4
next:
xor %eax,%eax
.irp addr,0x668cf0,0x70e620
mov $\addr,%edi
mov $4096,%ecx
rep stosl
.endr
mov $0xa580c0,%edi
mov $(0xe008/4),%ecx
rep stosl
mov $0x90a9d0,%edi
mov $64,%ecx
mov $0x11111111,%eax
rep stosl
movw $0,0x507488
mov 0x180004,%esi
push %esi
mov $12,%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
mov (%esi),%ax
mov %ax,0x803c40
mov 2(%esi),%ax
mov %ax,0x834f88
movzwl 4(%esi),%eax
mov %eax,0x83e4d0
movzwl 6(%esi),%eax
mov %eax,0x9d6344
movzwl 8(%esi),%eax
mov %eax,0x5474a4
mov 10(%esi),%ax
mov %ax,0x66d194
mov $1,%ecx
mov $0x41a9cd,%eax
call *%eax
dump 0x90a9d0,256
mov $0xa580c4,%esi
imul $28,(%esi),%ecx
add $4,%ecx
call trace_bytes
dump 0x668cf0,16384
dump 0x70e620,16384
decl 0x180000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

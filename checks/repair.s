.code32
cli
cld
mov $0x3ff000,%esp
.macro dump addr, count
mov $\addr,%esi
mov $\count,%ecx
call trace_bytes
.endm
movw $1,0x668ccc
movw $4,0x6df0f8
movw $0,0x507484
movw $50,0x6683d2
movw $50,0x6683d4
mov 0x180000,%eax
call trace_dword
next:
xor %eax,%eax
mov %ax,0x83a400
mov %ax,0x773408
mov %ax,0x805a54
mov %ax,0x83a3f0
mov $0x6df1b0,%edi
mov $125,%ecx
rep stosl
mov 0x180004,%esi
push %esi
mov $(12+224+16*1744),%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
mov 12(%esi),%ebx
lodsl
mov %eax,0x834a00(,%ebx,4)
lodsl
mov %eax,0x6df3b0
lodsw
mov %ax,0x763380(,%ebx,2)
lodsw
mov %ax,0x6e5b38
mov $0x805df0,%edi
mov $56,%ecx
rep movsl
mov $0x67fe10,%edi
mov $(16*1744/4),%ecx
rep movsl
push $0
mov $0x458b40,%eax
call *%eax
add $4,%esp
dump 0x805df0,224
dump 0x67fe10,(16*1744)
mov 0x834a00(,%ebx,4),%eax
call trace_dword
.irp addr,0x83a400,0x773408,0x805a54,0x83a3f0
dump \addr,2
.endr
dump 0x6df1b0,500
decl 0x180000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

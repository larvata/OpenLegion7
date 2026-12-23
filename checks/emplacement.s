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
movw $38,0x7168ce
movw $47,0x71693e
movw $57,0x716644
movw $35,0x716664
movl $102,0x71669c
movl $103,0x753430
movl $104,0x753418
.irp id,64,70
movl $\id,0x859590+4*\id
movl $1,0x719fd0+4*\id
.endr
mov 0x180000,%eax
call trace_dword
next:
.irp addr,0x668cf0,0x70e620,0x66da10,0x85a760
xor %eax,%eax
mov $\addr,%edi
mov $4096,%ecx
rep stosl
.endr
mov $0x71b230,%edi
mov $7,%ecx
mov $0x55555555,%eax
rep stosl
mov $0x71b600,%edi
mov $(220*1040/4),%ecx
rep stosl
movw $-1,0x804310
mov 0x180004,%esi
push %esi
mov $(32+224+4*1744),%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
mov (%esi),%eax
mov %eax,0x6df3b0
mov 4(%esi),%eax
mov %eax,0x90a27c
movzwl 8(%esi),%ebx
mov 10(%esi),%ax
mov %ax,0x6df0f8
mov 12(%esi),%ax
mov %ax,0x763384
movzwl 14(%esi),%eax
mov %eax,0x9094c8
movzwl 16(%esi),%eax
mov %eax,0x9d5a78
movzwl 18(%esi),%ecx
jecxz 2f
mov $0x71b600,%edi
1:
movl $0,(%edi)
add $1040,%edi
loop 1b
2:
movzwl 20(%esi),%eax
mov %eax,0x6cc850
mov 22(%esi),%ax
mov $0x672d80,%edi
mov $16384,%ecx
rep stosw
mov 24(%esi),%ax
dec %ax
mov %ax,0x6e5b38
add $32,%esi
imul $224,%ebx,%edi
add $0x805df0,%edi
push %edi
mov $56,%ecx
rep movsl
mov $0x67fe10,%edi
mov $(4*1744/4),%ecx
rep movsl
push %ebx
mov $0x45a520,%eax
call *%eax
add $4,%esp
pop %esi
mov $224,%ecx
call trace_bytes
dump 0x804310,2
dump 0x90a27c,4
dump 0x71b600,2080
dump 0x71b230,28
dump 0x1800a0,4
.irp addr,0x668cf0,0x70e620,0x66da10,0x85a760
dump \addr,16384
.endr
dump 0x672d80,32768
decl 0x180000
jnz next
jmp trace_finish

.org 1024
# 0x46f6b0. Keep the current effect voice from the last audible event.
mov 4(%esp),%al
mov %al,0x1800a0
mov 8(%esp),%al
mov %al,0x1800a1
mov 12(%esp),%al
mov %al,0x1800a2
mov 16(%esp),%al
mov %al,0x1800a3
ret
.include "trace_buffer.inc"

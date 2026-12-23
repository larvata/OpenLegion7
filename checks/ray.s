.code32
cli
cld
mov $0x3ff000,%esp
.macro dump addr,count
mov $\addr,%esi
mov $\count,%ecx
call trace_bytes
.endm
.set desc,0x190000
.set pairs,0x1a0000
.set pixels,0x2000000
movl $pixels,desc
movl $640,desc+4
movl $480,desc+8
movl $0x7bef7bef,0x4d8a98
movl $pairs,desc+0x38
# 0x497844 copies the writable line routine into the descriptor's buffer.
movl $0x199000,desc+0x3a70
movl $0x199000,desc+0x3a74
mov $0x49bd10,%esi
mov $0x199000,%edi
mov $4096,%ecx
rep movsl
dump 0x180000,4
movl $0x181000,0x180004
next:
mov 0x180004,%esi
push %esi
mov $20,%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
mov 16(%esi),%eax
mov %eax,0x4d97f0
movzwl 12(%esi),%eax
imul $65537,%eax
mov %eax,pairs+4*257*7
movzwl 14(%esi),%eax
imul $65537,%eax
mov $pixels,%edi
mov $(640*480/2),%ecx
rep stosl
push $7
.irp n,10,8,6,4,2,0
movswl \n(%esi),%eax
push %eax
.endr
mov $desc,%ecx
mov $0x497880,%eax
call *%eax
dump 0x4d97f0,4
dump pixels,640*480*2
decl 0x180000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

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
.set sprite,0x195000
.set pixels,0x2000000
movl $pixels,desc
movl $640,desc+4
movl $480,desc+8
movl $11,desc+0x10
movl $5,desc+0x14
movl $5,desc+0x1c
movl $6,desc+0x20
movl $0,desc+0x28
movl $5,desc+0x2c
movl $0x7bef7bef,0x4d8a98
mov $desc,%ebx
mov $0x4977db,%eax
call *%eax
movl $4,sprite
movw $10,sprite+4
movw $1,sprite+6
movw $1,sprite+8
movw $0,sprite+10
dump 0x180000,4
movl $0x181000,0x180004
next:
mov 0x180004,%esi
push %esi
mov $8,%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
movzwl 6(%esi),%eax
imul $65537,%eax
mov $pixels,%edi
mov $(640*480/2),%ecx
rep stosl
movzwl 4(%esi),%ecx
mov %cx,sprite+12
mov $sprite+14,%edi
jecxz 2f
1:
stosb
add $37,%al
loop 1b
2:
push $12
push $0
push $0
movswl 2(%esi),%eax
push %eax
movswl (%esi),%eax
push %eax
push $sprite
mov $desc,%ecx
mov $0x499c50,%eax
call *%eax
dump desc+0xa5c,4096
dump pixels,640*480*2
decl 0x180000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

.code32
# Run the original draw callback from each row of 0x4c0858.
cli
cld
mov $0x3ff000,%esp
.set unit,0x67fe10+3*0x6d0
movl $0xa580c0,0x4d7dd4
movw $1,0x668ccc
movw $1,0x75ba10
movw $5,0x7168ce
movw $6,0x71693e
movw $17,0x80315c
movw $13,0x7166a4
movw $12,0x85e76a
movw $19,0x85e768
mov 0x180000,%eax
call trace_dword
next:
mov 0x180004,%esi
mov $0x6d4,%ecx
push %esi
call trace_bytes
mov %esi,0x180004
pop %esi
lodsl
mov %ax,0x5474a0
shr $16,%eax
mov %eax,0x4af900
mov $unit,%edi
mov $(0x6d0/4),%ecx
rep movsl
movzwl unit+2,%eax
imul $76,%eax,%eax
mov 0x4c0858+0x40(%eax),%edx
mov %edx,unit+0xcc
mov unit+4,%ax
mov %ax,0x6df142
movl $0,0xa580c4
push $3
call *%edx
add $4,%esp
mov $unit,%esi
mov $0x6d0,%ecx
call trace_bytes
mov 0x4af900,%eax
call trace_dword
mov 0x4dea60+3*4,%eax
call trace_dword
mov 0xa580c4,%eax
call trace_dword
imul $28,%eax,%ecx
mov $0xa580c8,%esi
call trace_bytes
decl 0x180000
jnz next
mov $0x668cf0,%esi
mov $16384,%ecx
call trace_bytes
mov $0x70e620,%esi
mov $16384,%ecx
call trace_bytes
jmp trace_finish
.include "trace_buffer.inc"

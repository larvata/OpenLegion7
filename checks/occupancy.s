.code32
# Real UpDateVehicles with one live unit, slot 1, and the type 12 callback.
cli
cld
mov $0x3ff000,%esp
.set unit,0x67fe10+0x6d0
.set table,0x4c0858+12*76
.set cursor,0x190000
movl $0x180004,cursor
movw $1,0x6e5b38
movw $1,0x75ba10
movw $1,0x668ccc
movw $1,0x803c40
movw $3,0x6df0f8
mov $0x180000,%esi
mov $4,%ecx
call trace_bytes
next:
mov cursor,%esi
mov $5,%ecx
call trace_bytes
mov $unit,%edi
xor %eax,%eax
mov $0x6d0/4,%ecx
rep stosl
movw $2,unit
movw $12,unit+2
movw $1,unit+12
movl $0x190000,unit+0x10
movw $30,unit+0x14
movw $-1,unit+0x46
movw $-1,unit+0x48
movw $-1,unit+0xa0
movl $0x452f10,unit+0xc8
mov cursor,%esi
movzbl (%esi),%eax
shl $21,%eax
add $0x100000,%eax
mov %eax,unit+0x18
movzbl 1(%esi),%eax
shl $21,%eax
add $0x100000,%eax
mov %eax,unit+0x1c
movzbl 2(%esi),%eax
mov %ax,table+0x1c
movzbl 4(%esi),%eax
shl $16,%eax
mov %eax,unit+0x38
# Include the last 128 bytes before the occupancy grid and the first
# 128 after it. The prefilled cases also exercise the zero-only stores.
mov 3(%esi),%al
mov $0x6d38a0,%edi
mov $0x4100,%ecx
rep stosb
mov $0x83a4d0,%edi
mov $0x4000,%ecx
rep stosb
mov $0x451b00,%eax
call *%eax
mov $unit,%esi
mov $0x6d0,%ecx
call trace_bytes
mov $0x6d38a0,%esi
mov $0x4100,%ecx
call trace_bytes
mov $0x83a4d0,%esi
mov $0x4000,%ecx
call trace_bytes
addl $5,cursor
decl 0x180000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

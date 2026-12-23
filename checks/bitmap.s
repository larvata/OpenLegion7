.code32
base:
cli
cld
mov $0x3ff000,%esp
movl $0x180000,0x4d8a24
movl $0x200000,0x4d7dc8
movl $0x200000,0x180000
movl $640,0x180004
movl $480,0x180008
movl $11,0x180010
movl $5,0x180014
movl $5,0x18001c
movl $6,0x180020
movl $0,0x180028
movl $5,0x18002c
movb $0xe9,0x49c410
movl $(0x100020+open-base-0x49c415),0x49c411
movb $0xc3,0x49c330
movl $0x200000,%edi
movl $153600,%ecx
movl $0xa5a5a5a5,%eax
rep stosl
movb $68,0x507360
mov 0x180080,%eax
pushl %eax
movl $0x497270,%eax
call *%eax
addl $4,%esp
call trace_dword
# Report the open count and stream consumption without host pointers.
mov 0x180098,%eax
sub %eax,0x180090
mov $0x180088,%esi
mov $12,%ecx
call trace_bytes
mov $0x5509a0,%esi
mov $54,%ecx
call trace_bytes
mov $0x5509d8,%esi
mov $64,%ecx
call trace_bytes
mov $0x200000,%esi
mov $614400,%ecx
call trace_bytes
jmp trace_finish
open:
mov 4(%esp),%eax
mov %eax,0x180084
incl 0x180088
mov 0x18008c,%eax
cmp %eax,0x180088
ja serve
xor %eax,%eax
ret
serve:
mov $0x180090,%eax
ret
.include "trace_buffer.inc"

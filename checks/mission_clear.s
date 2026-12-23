.code32
cli
cld
mov $0x3ff000,%esp
mov $0x1d1000,%ebx
mov $310,%ebp
# Retain a visible marker in all serialized fields, including the grids
# and the save-only tails that have no active C++ readers.
mov $0xa5,%eax
1:
mov (%ebx),%edi
mov 4(%ebx),%ecx
rep stosb
add $8,%ebx
dec %ebp
jnz 1b
mov $0x87ac90,%edi
mov $0x8e810,%ecx
rep stosb
mov $0x435580,%eax
call *%eax
mov $0x1d1000,%ebx
mov $310,%ebp
1:
mov (%ebx),%esi
mov 4(%ebx),%ecx
call trace_bytes
add $8,%ebx
dec %ebp
jnz 1b
mov $0x87ac90,%ebx
1:
mov (%ebx),%eax
call trace_dword
add $0x10d00,%ebx
cmp $0x901490,%ebx
jb 1b
mov $0x9014a0,%esi
mov $0x8000,%ecx
call trace_bytes
jmp trace_finish
.include "trace_buffer.inc"

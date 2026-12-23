.code32
# 0x45f3a0, with the normal mouse, selection and command globals.
cli
cld
mov $0x3ff000,%esp
movl $0xa580c0,0x4d7dd4
movw $0,0x4d85a0
mov $0x180000,%esi
mov $4,%ecx
call trace_bytes
next:
mov 0x180008,%ebx
mov 0x180004,%esi
load:
mov (%ebx),%edi
mov 4(%ebx),%ecx
add $8,%ebx
test %ecx,%ecx
jz ready
rep movsb
jmp load
ready:
mov %esi,%ecx
mov 0x180004,%esi
sub %esi,%ecx
call trace_bytes
mov %esi,0x180004
mov $0x45f3a0,%eax
call *%eax
mov 0x180008,%ebx
save:
mov (%ebx),%esi
mov 4(%ebx),%ecx
add $8,%ebx
test %ecx,%ecx
jz done
call trace_bytes
jmp save
done:
decl 0x180000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

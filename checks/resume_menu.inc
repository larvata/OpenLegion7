# 0x41c860 receives Escape on the next main-loop iteration.
enter_options:
movl $0,0x1d0010
mov 0x1d1ffc,%ecx
mov %ecx,0x1d0004
shl $2,%ecx
mov $0x1d2000,%esi
mov $0x1d0100,%edi
rep movsl
movl $1,0x190358
movl $(0x100020+resume_write-base),0xac44f0
movl $(0x100020+resume_delete-base),0xac4550
movl $0x1d2300,0x1d22f0
movw $1,0x71b3e2
ret
save_raw:
mov $0x1d2200,%eax
ret
save_slot:
mov $0x1d2220,%eax
ret
read_raw:
mov $0x1d2240,%eax
ret
resume_delete:
incl 0x1d22f4
mov $1,%eax
ret $4
resume_write:
push %esi
push %edi
mov 0x1d22f0,%edi
.irp arg,12,16,20,24
mov \arg(%esp),%esi
1:
cmp $0x1d3000,%edi
jae failed
lodsb
stosb
test %al,%al
jnz 1b
.endr
mov %edi,0x1d22f0
pop %edi
pop %esi
mov $1,%eax
ret $16
save_result:
call allocation_trace
region 0x1d0010,4
region 0x1d22f4,8
region 0x1d22fc,4
region 0x1d22ec,4
mov 0x1d22f0,%eax
sub $0x1d2300,%eax
call trace_dword
mov %eax,%ecx
mov $0x1d2300,%esi
call trace_bytes
mov 0x1d2220,%eax
sub $0xc400000,%eax
call trace_dword
mov %eax,%ecx
mov $0xc400000,%esi
call trace_bytes
jmp trace_finish

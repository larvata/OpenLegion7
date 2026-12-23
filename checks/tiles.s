.code32
cli
cld
jmp start
.include "graphic_files.inc"
.org 1216
# EDI is the next horizontal pair. Reproduce displaced instructions.
push %eax
mov %edi,%eax
sub 0x859520,%eax
inc %eax
cmpl $8,0x181230
jb file_boundary
add 0x859520,%eax
sub $0x2000000,%eax
cmp 0xa10c24,%eax
jb readable
add $0x2000000,%eax
sub 0x859520,%eax
jmp overrun
file_boundary:
cmp 0xa133c0,%eax
jae overrun
readable:
pop %eax
movb (%edi),%al
inc %edi
inc %edi
xor %ecx,%ecx
push $0x40883b
ret
overrun:
dec %eax
mov %eax,0x181240
jmp report

.macro dump base,size
mov $\base,%esi
mov $\size,%ecx
call trace_bytes
.endm
start:
movl $2,0x4b5658
movw $-1,0x835034
movw $1,0xa06fd0
movl $0x2000000,0xa06fa0
movl $0x800000,0xa10c24
movl $0,0x4d8a24
movl $0,0x181230
again:
mov $0x3ff000,%esp
mov $0x3ff400,%ebp
movl $0,0x181240
movl $0,0xa06f9c
movl $0,0xa10c28
movw $0,0x4aebdc
movw $0,0x4d7df0
movl $0,0x6cc850
mov 0x181230,%eax
cmp $8,%eax
jb terrain
# The same terrain 2 load with an explicitly initialized arena.
mov $0x2000000,%edi
mov $0x800000,%ecx
je fill_tail
mov $0x6000000,%ecx
fill_tail:
mov %ecx,0xa10c24
mov $0xa5a5a5a5,%eax
shr $2,%ecx
rep stosl
mov $6,%eax
terrain:
mov %eax,%ecx
and $3,%ecx
mov %cx,0x70db34
shr $2,%eax
mov %eax,0x5474a4
movw $3,0x8574f8
mov $0x40ff40,%eax
call *%eax
report:
mov $0xe9,%dx
dump 0x181240,4
dump 0x835030,4
dump 0x6cc850,4
dump 0xa133c0,4
dump 0xa06f9c,4
dump 0x4aebdc,2
movzwl 0x4aebdc,%ebx
sub $3,%ebx
cmp $1,%ebx
jb failed
cmp $4,%ebx
ja failed
mov $3,%ebp
next:
mov 0xa06fe0(,%ebp,4),%esi
mov 0xa0be00(,%ebp,4),%ecx
call trace_bytes
inc %ebp
dec %ebx
jnz next
cmpl $8,0x181230
jb advance
mov 0x859520,%esi
add $2767556,%esi
mov $0x2800000,%ecx
cmpl $8,0x181230
je dump_tail
# Include 16 guard bytes after the last original store.
mov 0x859520,%ecx
add $22982004,%ecx
dump_tail:
sub %esi,%ecx
call trace_bytes
advance:
incl 0x181230
cmpl $10,0x181230
jl again
jmp trace_finish
.include "trace_buffer.inc"

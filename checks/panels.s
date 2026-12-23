.code32
cli
cld
jmp start
.set FILE_TABLE,0x190000
.include "graphic_files.inc"
.include "fog_heap.inc"
.macro dump base,size
mov $\base,%esi
mov $\size,%ecx
call trace_bytes
.endm
# Replay the displaced store and test. Capture the actual count from
# 0x4084ad on the two calls that reuse the previous bank pointer.
.org 1344
mov %edx,0x2c(%esp)
cmpl $0x4129ea,0x34(%esp)
jne 1f
mov %edx,0x181248
1:
cmpl $0x412a15,0x34(%esp)
jne 2f
mov %edx,0x18124c
2:
test %edx,%edx
push $0x4084b7
ret
# Stop the 0x412a10 call before the first header read outside gunanim.
.org 1408
cmpl $0x412a15,0x34(%esp)
jne ordinary
cmpl $16,0x181230
jb file_limit
cmpl $0x2800000,%ecx
jb ordinary
jmp outside
file_limit:
cmpl $30522,%edx
jb ordinary
outside:
movl $0x4084d1,0x181258
mov %edx,0x181250
push $0x408721
ret
ordinary:
mov (%ecx),%ax
lea 4(%ecx),%ebx
push $0x4084d7
ret
# For the controlled tail, guard both PE reads at the arena limit.
.org 1536
cmpl $0x2800000,%ecx
jb 1f
movl $0x4085d8,0x181258
position:
sub 0x71669c,%ecx
mov %ecx,0x181250
push $0x408721
ret
1:
mov (%ecx),%dl
inc %ecx
dec %edi
test %edi,%edi
push $0x4085de
ret
.org 1600
cmpl $0x2800000,%ecx
jb 1f
movl $0x4085e0,0x181258
jmp position
1:
mov (%ecx),%al
inc %ecx
mov %al,0x10(%esp)
push $0x4085e7
ret
start:
mov $0x3ff000,%esp
mov $0x3ff400,%ebp
movl $1,0x4b5658
movl $1,0x4b564c
movw $-1,0x835034
movw $1,0xa06fd0
movl $0x2000000,0xa06fa0
movl $0x800000,0xa10c24
movl $0,0x4d8a24
movl $0,0x181230
movl $0,0x181244
again:
movl $0,0xa06f9c
movl $0,0xa10c28
movw $0,0x4aebdc
movw $0,0x4d7df0
movl $0,0x4aebe8
mov 0x181230,%eax
cmp $16,%eax
jb original_case
mov $0x2000000,%edi
mov $0x200000,%ecx
xor %eax,%eax
rep stosl
movl $1,0x4b564c
mov 0x181230,%eax
sub $12,%eax
original_case:
mov %eax,%ecx
and $3,%ecx
mov %cx,0x70db34
cmp $8,%eax
jb full_pass
movl $0,0x4b564c
full_pass:
shr $2,%eax
and $1,%eax
mov %eax,0x5474a4
xor %eax,%ecx
and $1,%ecx
mov %cx,0x5474b4
mov %ecx,0x753854
movl $0,0x853024
movl $0,0x6dd2d0
movl $0,0x6dd190
test %eax,%eax
jz normal
# The hook returns via the ordinary epilogue before the invalid read.
movb $0xc3,0x412a18
normal:
movw $-1,0x834f8a
mov $0xa5a5a5a5,%eax
mov $0x803440,%edi
mov $110,%ecx
rep stosl
mov $0x71b350,%edi
mov $11,%ecx
rep stosw
mov $0x756860,%edi
mov $11,%ecx
rep stosw
xor %eax,%eax
mov $0x70e360,%edi
mov $11,%ecx
rep stosl
movw $3,0x8574f8
mov $0x40ff40,%eax
call *%eax
mov %ax,0x181254
mov $0xe9,%dx
dump 0x4aebe8,4
dump 0xa133c0,4
dump 0xa06f9c,4
dump 0x4aebdc,2
cmpl $1,0x4b564c
jne overlays
.irp slot,0x719fa0,0x668ce0,0x6724a4,0x763370,0x716678,0x78bd90,0x85e770,0x803428,0x7166a8,0x6683e0,0x66cd10,0x66cdb8,0x66d904
dump \slot,4
.endr
.irp slot,0x803430,0x77b450,0x7ffed4,0x671a10,0x8532d0,0x834f8c,0x66cdc4,0x83a4c0,0x716670,0x6ccad0,0x9d5a68,0x9d5a64,0x9d5a60,0x9d5a5c,0x9d5a58,0x9d5a54,0x803438,0x6ce120,0x6dd204
dump \slot,4
.endr
dump 0x6dd2d0,4
dump 0x6dd190,4
.irp slot,0x7733a0,0x7166a0,0x7f7e20,0x8042f0,0x7733d8,0x6dd274,0x66cdc0,0x7ffea0,0x668ca4,0x83a340
dump \slot,4
.endr
.irp slot,0x839314,0x839318,0x83931c,0x839320,0x839324,0x839328,0x839310,0x83932c,0x71b320,0x78fdd0
dump \slot,4
.endr
.irp slot,0x79fde0,0x70d824,0x6dd2e4,0x75ed44,0x66cda8,0x762f58,0x66cdb4,0x853024,0x6dd2e8,0x70db70
dump \slot,4
.endr
.irp slot,0x77b4b0,0x672d4c,0x6d3914,0x719f80,0x6683c4,0x66d410,0x6683c0,0x858510,0x7533c0,0x762f50
dump \slot,4
.endr
.irp slot,0x7166b8,0x71a160,0x7fbe40,0x7ffed8,0x804060,0x804710,0x85e764,0x805de4,0x839300,0x859530
dump \slot,4
.endr
.irp slot,0x859534,0x859538,0x85953c,0x859540,0x859544,0x859548,0x85954c,0x716650,0x6df3d0,0x80342c
dump \slot,4
.endr
.irp slot,0x7ffe80,0x773404,0x6dd2e0,0x716d60,0x70da48,0x6e5c20,0x803110,0x672d44,0x8056c4,0x8042f8
dump \slot,4
.endr
.irp slot,0x804064,0x8046e0,0x71a164,0x6df134,0x70d870,0x80430c,0x8464e4,0x716d40,0x672d48,0x67ad80
dump \slot,4
.endr
.irp slot,0x6ccad4,0x803e70,0x71669c,0x753430,0x753418
dump \slot,4
.endr
cmpl $0,0x5474a4
je rest
dump 0x181248,12
dump 0x181258,4
cmpl $16,0x181230
jb fog_snapshot
mov 0x71669c,%esi
mov $0x2800000,%ecx
sub %esi,%ecx
call trace_bytes
jmp fog_snapshot
rest:
.irp slot,0x6dd178,0x804308,0x70d850,0x67fd90,0x77b4d0,0x803434,0x804330,0x7568c4,0x66cdb0,0x71b3b4
dump \slot,4
.endr
.irp slot,0x66d900,0x672d70,0x83a3f8,0x7166b0,0x6dd2d4,0x6e5c40,0x6683bc,0x6724a0,0x70db1c,0x6ccf00
dump \slot,4
.endr
.irp slot,0x804300,0x75ed4c,0x6df0f4,0x66cd2c
dump \slot,4
.endr
overlays:
dump 0x181254,2
dump 0x834f8a,2
dump 0x803440,440
dump 0x71b350,22
dump 0x756860,22
dump 0x70e360,44
cmpl $1,0x4b564c
jne blocks
fog_snapshot:
dump 0x5abd00,4096
mov 0xa57560,%esi
mov $25600,%ecx
call trace_bytes
blocks:
mov $3,%ebp
next:
mov 0xa06fe0(,%ebp,4),%esi
mov 0xa0be00(,%ebp,4),%ecx
call trace_bytes
inc %ebp
movzwl 0x4aebdc,%eax
cmp %eax,%ebp
jne next
cmpl $1,0x4b564c
jne done_case
# The image at 0xa57560 precedes 0x408730. Even reduced banks
# receive the sixteen full 32 x 32 writes. Compare two successive
# calls at each starting phase, including both wrapping carries.
.irp phase,0,1,2,3
movl $(0x7fc000+\phase*0x1ff000),0xa57564
movl $(0x3f0000+\phase*0x3f0000),0xa57568
movl $(0x7fffff+\phase*0x3fe000),0xa57558
movl $(0x7f0000+\phase*0x210000),0xa5755c
.rept 2
pushl 0x763370
mov $0x495bb0,%eax
call *%eax
add $4,%esp
dump 0xa57564,8
dump 0xa57558,8
mov 0x763370,%esi
mov $16740,%ecx
call trace_bytes
.endr
.endr
mov $0x495ba0,%eax
call *%eax
cmpl $0,0x181244
jne failed
done_case:
mov $0x3ff400,%ebp
incl 0x181230
cmpl $20,0x181230
jl again
jmp trace_finish
.include "trace_buffer.inc"

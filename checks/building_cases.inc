# Direct 0x420180 reservations, after all unit checks.
xor %eax,%eax
fill 0x805df0,800*224
movl $0x10000,0x805df0
movl $0x10000,0x805dfc+224
movw $-12,0x803c48
.macro reserve team
movw $123,0x83a402
push $\team
mov $0x420180,%eax
call *%eax
add $4,%esp
mov $0xe9,%dx
call trace_al
mov %ah,%al
call trace_al
region 0x83a402,2
region 0x805df0,800*224
.endm
reserve 2
reserve 1
mov $0x805df0,%edi
mov $796,%ecx
1:
movl $1,(%edi)
add $224,%edi
loop 1b
reserve 3
reserve 1
movw $2,0x803c40
movw $3,0x834f88
movw $32767,0x803c48
movl $0,0x805df0+531*224
reserve 2
movl $0,0x805df0+530*224
reserve 2
reserve 3
movl $0,0x805df0+532*224
reserve 3

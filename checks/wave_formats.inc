# Script waveOutOpen query results independently of actual open.
.org 0x1000
push %esi
mov $0xe9,%dx
lea 28(%esp),%esi
mov $4,%ecx
rep outsb
mov 16(%esp),%esi
mov $18,%ecx
rep outsb
pop %esi
xor %eax,%eax
cmpl $9,24(%esp)
jne opening
cmpl $0,0x180044
je 1f
decl 0x180044
mov $32,%eax
1:
ret $24
opening:
cmpl $0,24(%esp)
jne failed
mov 0x180040,%ecx
mov 12(%ecx),%eax
ret $24

format_begin:
movl $0x101020,0xac4690
movl $0x101420,0x180040
jmp restart

format_next:
addl $16,0x180040
mov 0x180040,%eax
cmpl $0,(%eax)
je direct_begin
jmp restart

format_test:
mov 0x180040,%esi
mov 8(%esi),%eax
mov %eax,0x180044
pushl (%esi)
mov $0x4893b0,%eax
call *%eax
add $4,%esp
push $250
pushl 4(%esi)
push $0
mov $0x486a1f,%eax
call *%eax
add $12,%esp
mov %eax,0x180048
mov $0xe9,%dx
mov $0x180048,%esi
mov $4,%ecx
rep outsb
mov $0x549320,%esi
mov $4,%ecx
rep outsb
mov $0x547751,%esi
outsb
test %eax,%eax
jne format_next
mov $0x547738,%esi
mov $8,%ecx
rep outsb
mov $0xa57444,%esi
mov $4,%ecx
rep outsb
mov $0xa57480,%esi
mov $18,%ecx
rep outsb
mov 0xa5746c,%esi
mov 0xa57444,%ecx
rep outsb
mov 0xa57488,%eax
shr $3,%eax
mov %eax,0x18004c
inc %eax
mov %eax,0x180018
mov $3,%ebp
jmp callbacks

.org 0x1400
# Requested rate, mode, rejected queries, actual open result.
.irp n,0,1,2,3,4,5,6,7,8,9,10,11,12
.long 44000,3,\n,0
.endr
.irp rate,44000,22050,11025
.irp mode,0,1,2,3,4,5,6,7
.long \rate,\mode,0,0
.endr
.endr
.long 11025,3,3,0
.long 11025,3,4,0
.long 44000,3,2,7
.long 33074,3,0,0
.long 33075,3,0,0
.long 4000,3,0,0
.long 0

.code32
sample_base:
cli
cld
mov $0x3ff000,%esp
movl $1,0x4c4620
movl $0,0x4aebe4
movl $0,0x4c4628
movl $0x100220,0x4d7c28
movl $0x2000000,0x180008
mov $0x181000,%ebp
next:
cmpl $0,(%ebp)
je done
mov %ebp,0x180000
movl $0,0x180004
lea 8(%ebp),%eax
push %eax
mov $0x46f9f0,%eax
call *%eax
add $4,%esp
mov 0x4c4628,%ecx
cmp 0x5b64fc(,%ecx,4),%eax
jne failed
test %eax,%eax
setne 0x180005
mov %cl,0x180006
mov $0xe9,%dx
mov $0x180004,%esi
mov $3,%ecx
rep outsb
test %eax,%eax
je advance
mov %eax,%edi
mov %eax,%esi
mov $56,%ecx
rep outsb
mov $0x18000c,%esi
mov $4,%ecx
rep outsb
mov 0x38(%edi),%esi
mov 0x18000c,%ecx
rep outsb
advance:
add $64,%ebp
jmp next
done:
jmp playback
exit:
mov $1,%al
out %al,$0xf4
hlt
failed:
mov $2,%al
out %al,$0xf4
hlt

.org 512
# Bump allocation. Poison the payload so padding must be written.
push %edi
mov 0x180008,%edi
mov 8(%esp),%ecx
mov %ecx,0x18000c
add $15,%ecx
and $-16,%ecx
add %ecx,0x180008
push %edi
mov $0xa5,%al
rep stosb
pop %eax
pop %edi
ret
.org 576
mov 0x180000,%eax
ret
.org 608
xor %eax,%eax
ret
.org 640
incl 0x180004
ret
playback:
mov $0x48944d,%eax
call *%eax
mov $0x46f539,%eax
call *%eax
movb $1,0x549366
movl $0x200000,0x549350
movl $0x240000,0x549340
movl $0x250000,0x549338
movl $0x270000,0x549348
movb $0xc3,0x270000
movl $0x280000,0x547760
movl $0x2c0000,0xa5746c
movw $1,0x4d85a0
cmpl $4,0x18001c
jae format_test
cmpl $0,0x18001c
jne configured
push $44000
mov $0x4893b0,%eax
call *%eax
add $4,%esp
push $250
push $3
push $0
mov $0x486a1f,%eax
call *%eax
add $12,%esp
movl $1,0x54932c
mov $0x4882bf,%eax
call *%eax
mov 0x180010,%ecx
mov 0x5b64fc(,%ecx,4),%eax
mov %eax,0x4b95f0
mov $0x40d5cb,%eax
call *%eax
mov $0xe9,%dx
mov $0x549320,%esi
mov $8,%ecx
rep outsb
mov $0x547751,%esi
mov $1,%ecx
rep outsb
mov $0x54777c,%esi
mov $160,%ecx
rep outsb
push $18000
push $0x300000
mov $0x488efa,%eax
call *%eax
add $8,%esp
mov $0xe9,%dx
mov $0x300000,%esi
mov $72000,%ecx
rep outsb
# Four pairs, then a ninth event with sample defaults.
movl $2,0x54932c
burst:
mov $0x40d5cb,%eax
call *%eax
incl 0x54932c
cmpl $6,0x54932c
jb burst
mov 0x180014,%ecx
push $255
push $-1
push $255
push $0
push 0x5b64fc(,%ecx,4)
mov $0x46f780,%eax
call *%eax
add $20,%esp
mov $0xe9,%dx
mov $0x54777c,%esi
mov $640,%ecx
rep outsb
push $4097
push $0x300000
mov $0x488efa,%eax
call *%eax
add $8,%esp
mov $0xe9,%dx
mov $0x300000,%esi
mov $16388,%ecx
rep outsb
restart:
mov $0x489623,%eax
call *%eax
incl 0x18001c
movl $0,0x54932c
jmp playback

.org 1280
# Profile integer adapter, in the order read by 0x450eab.
mov 8(%esp),%eax
cmp (%esi),%eax
jne failed
mov 4(%esi),%eax
add $8,%esi
cmp $-1,%eax
jne 1f
mov 12(%esp),%eax
1:
ret $16

configured:
mov $0x100520,%ebx
mov $0x180020,%esi
mov $1,%edi
mov $0x450eab,%eax
call *%eax
movl $0,0xac2930
mov $0x414c94,%eax
call *%eax
cmpl $3,0x18001c
jne 3f
mov $0x40d5cb,%eax
call *%eax
3:
movl $22051,0x180018
mov $10,%ebp
callbacks:
sub $20,%esp
mov $0x4864f7,%eax
call *%eax
mov $0xe9,%dx
mov $0x547738,%esi
mov $8,%ecx
rep outsb
mov $0x549324,%esi
mov $4,%ecx
rep outsb
mov $0x54932c,%esi
mov $4,%ecx
rep outsb
mov $0x5477b1,%esi
mov $1,%ecx
rep outsb
mov 0xa5746c,%esi
mov 0xa57444,%ecx
rep outsb
cmpl $4,0x18001c
jb 4f
cmp $3,%ebp
jne 5f
mov $0x40d5cb,%eax
call *%eax
mov 0x180014,%ecx
push $255
push $-1
push $255
push $0
push 0x5b64fc(,%ecx,4)
mov $0x46f780,%eax
call *%eax
add $20,%esp
5:
mov 0x18004c,%eax
cmp $2,%ebp
jne 6f
imul $7,%eax
6:
add %eax,0x180018
jmp 7f
4:
cmp $10,%ebp
jne 2f
mov $0x40d5cb,%eax
call *%eax
2:
addl $22050,0x180018
7:
dec %ebp
jnz callbacks
cmpl $3,0x18001c
je format_begin
ja format_next
movl $21,0x180024
movl $117,0x18002c
movl $22050,0x180034
movl $3,0x18003c
cmpl $2,0x18001c
jne restart
movl $11025,0x180034
jmp restart

.include "wave_formats.inc"
.include "direct_audio.inc"

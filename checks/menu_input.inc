sample_input:
mov 0x1d0010,%eax
cmp 0x1d0004,%eax
jae failed
incl 0x1d0010
shl $4,%eax
lea 0x1d0100(%eax),%esi
mov $0x4aea3c,%edi
movsw
add $2,%edi
movsw
add $2,%edi
movsw
mov $0x71b3e0,%edi
xor %eax,%eax
mov $128,%ecx
rep stosl
mov $5,%ecx
1: lodsw
test %ax,%ax
jz 2f
movw $1,0x71b3e0(,%eax,2)
2: loop 1b
ret

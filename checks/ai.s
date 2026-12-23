.code32
base:
cli
cld
mov $0x3ff000,%esp
.macro redirect address,target
movb $0xe9,\address
mov $(0x100020+\target-base),%eax
sub $(\address+5),%eax
mov %eax,\address+1
.endm
redirect 0x421d40,dispatch
redirect 0x424c20,dispatch
redirect 0x404912,done
redirect 0x405060,failed
movl $0x190000,0x175000
movw $1,0x803c40
movw $3,0x668ccc
movw $798,0x83a402
movl $1,0x805df0+798*224
movl $0,0x805df4+798*224
movl $18,0x805e08+798*224
movl $52,0x805e0c+798*224
next:
mov 0x175000,%esi
mov $0xe9,%dx
mov $4,%ecx
rep outsb
sub $4,%esi
lodsl
test %eax,%eax
js exit
mov %ax,0x5474b4
shr $16,%eax
mov %ax,0x6cdf10
mov %esi,0x175000
movw $77,0x8349f0
mov $0x834a00,%edi
mov $8,%ecx
xor %eax,%eax
rep stosl
mov $0x4040f8,%eax
jmp *%eax
dispatch:
push %esi
mov $0xe9,%dx
lea 4(%esp),%esi
mov $4,%ecx
rep outsb
.rept 4
mov $2,%ecx
rep outsb
add $2,%esi
.endr
call state
pop %esi
ret
state:
mov $0x834a00,%esi
mov $32,%ecx
rep outsb
mov $0x4adb30,%esi
mov $2,%ecx
rep outsb
mov $0x8349f0,%esi
mov $2,%ecx
rep outsb
ret
done:
mov $0xe9,%dx
lea 0x54(%esp),%esi
mov $4,%ecx
rep outsb
call state
jmp next
failed:
mov $2,%al
out %al,$0xf4
hlt
exit:
mov $1,%al
out %al,$0xf4
hlt
.include "table_files.inc"

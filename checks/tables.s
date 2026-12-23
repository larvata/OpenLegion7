.code32
cli
cld
mov $0x3ff000,%esp
mov $0x402390,%eax
call *%eax
mov $0xe9,%dx
.macro dump base, count
mov $\base,%esi
mov $\count,%ecx
rep outsb
.endm
dump 0x4bb7b8,40*516
dump 0x4c0858,50*76
dump 0x4c1730,45*32
dump 0x4b5ee8,1600
dump 0x5b4d30,80*76
dump 0x5b64f0,4
dump 0x716d80,12800
dump 0x8532e0,12800
dump 0x7ffef0,12800
dump 0x4afc00,4096
dump 0x4b9e88,2048
jmp random_cases
exit:
mov $1,%al
out %al,$0xf4
hlt
.include "table_files.inc"

random_cases:
# Opposite starting parities let each of the four routines visit all entries.
mov $0x1234ffff,%edi
seed:
push %edi
mov $0x40c9e0,%eax
call *%eax
add $4,%esp
.macro states
mov $0xe9,%dx
dump 0x90a27c,4
dump 0x9d49c0,4
dump 0x4d97f0,4
.endm
states
mov $512,%ebx
.macro draw target, arg
push $\arg
mov $\target,%eax
call *%eax
add $4,%esp
push %eax
mov $0xe9,%dx
mov %esp,%esi
mov $4,%ecx
rep outsb
pop %eax
states
.endm
again:
draw 0x40ca00,0x3555
draw 0x40ca90,97
draw 0x40ca60,0x7fff
draw 0x40ca30,61
dec %ebx
jnz again
test %edi,%edi
jz exit
xor %edi,%edi
jmp seed

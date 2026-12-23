.code32
cli
cld
mov $0x3ff000,%esp
mov $0x402390,%eax
call *%eax
mov $0xe9,%dx
.macro dump address, count
mov $\address,%esi
mov $\count,%ecx
rep outsb
.endm
dump 0x181004,4
movw $14,0x83a402
movw $14,0x6e5b38
movw $1,0x6df0f8
next_case:
mov 0x181000,%ebx
mov %ebx,%esi
mov $24+15*0xe0+15*0x6d0+220*0x410,%ecx
rep outsb
mov %esi,0x181000
mov (%ebx),%eax
mov %eax,0x83e4d0
mov 4(%ebx),%eax
mov %eax,0x9d5a28
mov 8(%ebx),%eax
mov %eax,0x6df3b0
mov 12(%ebx),%eax
mov %ax,0x804310
mov 20(%ebx),%eax
mov %eax,0x4d97f0
movw $0,0x6df3d4
movl $0,0x9d6304
lea 24(%ebx),%esi
mov $0x805df0,%edi
mov $15*0xe0/4,%ecx
rep movsl
mov $0x67fe10,%edi
mov $15*0x6d0/4,%ecx
rep movsl
mov $0x71b600,%edi
mov $220*0x410/4,%ecx
rep movsl
mov 16(%ebx),%ebp
1:
push $0
call *0x4c1ae4
add $4,%esp
mov $0xe9,%dx
dump 0x4d97f0,4
dump 0x804310,2
dump 0x6df3d4,2
dump 0x9d6304,4
dump 0x71b68c,4
dec %ebp
jnz 1b
dump 0x805df0,15*0xe0
dump 0x67fe10,15*0x6d0
dump 0x71b600,220*0x410
decl 0x181004
jnz next_case
jmp allocation

.include "table_files.inc"
allocation:
# Capacity boundary for normal and reserved slots. Preserve stale data.
mov $0x71b600,%edi
mov $220*0x410/4,%ecx
mov $0x55555555,%eax
rep stosl
movw $-1,0x804310
mov $0x71b600,%edi
mov $220,%ecx
1:
movl $0,(%edi)
add $0x410,%edi
loop 1b
xor %ebx,%ebx
2:
mov %ebx,%eax
xor %edx,%edx
mov $45,%ecx
div %ecx
call allocate
inc %ebx
cmp $205,%ebx
jb 2b
mov $11,%edx
call allocate
mov $16,%ebx
3:
mov $27,%edx
call allocate
dec %ebx
jnz 3b
dump 0x71b600,220*0x410
mov $1,%al
out %al,$0xf4
hlt

allocate:
push $-23
push $45
push $-32768
push $32767
push $2
push %edx
mov $0x429de0,%eax
call *%eax
add $24,%esp
mov $0xe9,%dx
out %al,%dx
mov %ah,%al
out %al,%dx
dump 0x804310,2
ret

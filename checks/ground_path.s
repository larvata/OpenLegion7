.code32
cli
cld
mov $0x3ff000,%esp
.set unit,0x67fe10
.set rows,0x6e75c0
.set stride,0x2ef4
.macro copyTo addr, count
mov $\addr,%edi
mov $(\count/4),%ecx
rep movsl
.endm
.macro dump addr, count
mov $\addr,%esi
mov $\count,%ecx
call trace_bytes
.endm
.irp index,1,2,3,4,5
movw $2,unit+0x6d0*\index
movw $4,unit+0x6d0*\index+2
movw $1,unit+0x6d0*\index+12
.endr
movw $13,unit+0x6d0*2+2
movw $1,unit+0x6d0*3
movl $32,unit+0x6d0*4+0x2c
movw $5,unit+0x6d0*5+0x62
.set building,0x805df0+224
movl $2,building
movl $50,building+24
movl $50,building+28
movl $4,building+32
movl $3,building+36
mov 0x180000,%eax
call trace_dword
next:
mov 0x180004,%esi
push %esi
mov $(8+0x6d0+5*16384),%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
movzwl (%esi),%ebx
movzwl 4(%esi),%eax
mov %ax,unit+0x6d0+12
mov %eax,building+8
mov 2(%esi),%ax
mov $0x78fde0+2*8192+27*128,%edi
mov $64,%ecx
rep stosw
add $8,%esi
copyTo unit,0x6d0
copyTo 0x8352f0,16384
copyTo 0x6d3920,16384
copyTo 0x773450,32768
copyTo 0x8464f0,16384
mov $rows,%edi
mov $0x55555555,%eax
mov $(13*stride/4),%ecx
rep stosl
xor %ecx,%ecx
mov $rows,%edi
1:
xor %eax,%eax
cmp %ebx,%ecx
sbb %ax,%ax
not %ax
mov %ax,(%edi)
add $stride,%edi
inc %ecx
cmp $13,%ecx
jb 1b
cmp $13,%ebx
jb 2f
dec %ebx
2:
imul $stride,%ebx,%ebx
add $rows,%ebx
movl $160,0x180008
step:
push $0
push $(unit+0xd4)
mov $0x438fb0,%eax
call *%eax
add $8,%esp
dump unit,0x6d0
mov %ebx,%esi
mov $stride,%ecx
call trace_bytes
decl 0x180008
jz done
cmpw $2,unit+0xd4
je step
cmpw $666,unit+0xd4
je step
done:
decl 0x180000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

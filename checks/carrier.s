.code32
cli
cld
mov $0x3ff000,%esp
.macro dump addr, count
mov $\addr,%esi
mov $\count,%ecx
call trace_bytes
.endm
movw $1,0x668ccc
movw $1,0x75ba10
movw $5,0x6e5b38
movw $4,0x83a402
movw $0,0x834f94
mov $0x8352f0,%edi
mov $16384,%ecx
mov $1,%al
rep stosb
dump 0x180000,4
next:
xor %eax,%eax
.irp addr,0x668cf0,0x70e620,0x6d3920
mov $\addr,%edi
mov $4096,%ecx
rep stosl
.endr
mov $0x4f7358,%edi
mov $16384,%ecx
rep stosl
mov $0x671a20,%edi
mov $42,%ecx
rep stosl
mov $0x773410,%edi
mov $19,%ecx
rep stosw
movw $17,0x6dd174
movw $8,0x6e75c0+2*0x2ef4
movw $0,0x507474
movw $0,0x66ccf0
movw $0,0x668910
movl $0,0x4af798
movl $0,0x4af79c
movl $0,0x9e2d80
mov 0x180004,%esi
push %esi
mov $(16+6*1744+5*224),%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
lodsl
mov %eax,0x6df3b0
.irp addr,0x8351d0,0x6df0f8,0x71667c,0x803c40,0x4aee00
lodsw
mov %ax,\addr
.endr
lodsw
mov %ax,0x4d97f0
and $1023,%eax
mov %eax,0x9d49c0
mov %eax,0x90a27c
mov $0x67fe10,%edi
mov $(1744*6/4),%ecx
rep movsl
mov $0x805df0,%edi
mov $(224*5/4),%ecx
rep movsl
push $3
call *0x67fe10+3*1744+0xc8
add $4,%esp
.irp addr,0x4d97f0,0x9d49c0,0x90a27c,0x4af798,0x4af79c,0x9e2d80
dump \addr,4
.endr
.irp addr,0x6e75c0+2*0x2ef4,0x507474,0x66ccf0,0x668910,0x6dd174
dump \addr,2
.endr
dump 0x671a20,168
dump 0x773410,38
dump 0x67fe10,1744*6
dump 0x805df0,224*5
dump 0x668cf0,16384
dump 0x70e620,16384
dump 0x6d3920,16384
mov $0x4f7358,%ebx
3:
mov %ebx,%esi
mov $256,%ecx
call trace_bytes
add $1024,%ebx
cmp $0x507358,%ebx
jb 3b
decl 0x180000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

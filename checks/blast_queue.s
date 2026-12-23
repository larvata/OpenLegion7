.code32
cli
cld
mov $0x3ff000,%esp
mov $0x402390,%eax
call *%eax
jmp start
.include "table_files.inc"
.macro dump address,count
mov $\address,%esi
mov $\count,%ecx
call trace_bytes
.endm
.macro targets
dump 0x4d97f0,4
dump 0x804310,2
dump 0x805df0,15*224
dump 0x67fe10,15*1744
dump 0x71b600,32*1040
.endm
start:
movw $1,0x803c40
movw $1,0x668ccc
movw $1,0x6df0f8
movl $5,0x6df3b0
movw $0,0x4d85a0
movl $0,0x83e4d0
dump 0x181000,4
next:
xor %eax,%eax
.irp addr,0x4af798,0x4af79c,0x9e2d80
mov %eax,\addr
.endr
.irp addr,0x83a3f6,0x66d910,0x668910,0x804310,0x6df3d4
mov %ax,\addr
.endr
movl $1,0x9d6304
mov $0x71b600,%edi
mov $(220*260),%ecx
rep stosl
mov $0x671a20,%edi
mov $(64*42/4),%ecx
rep stosl
mov $0x79fdf0,%edi
mov $(64*44/4),%ecx
rep stosl
mov $0x773410,%edi
mov $19,%ecx
rep stosw
mov 0x181004,%esi
push %esi
mov $(16+15*1968+1040),%ecx
call trace_bytes
mov %esi,0x181004
pop %esi
mov (%esi),%eax
mov %eax,0x4d97f0
movzwl 4(%esi),%eax
mov %eax,0x181008
mov %ax,0x66ccf0
mov 6(%esi),%ax
mov %ax,0x834f94
mov 8(%esi),%ax
mov %ax,0x71667c
movzwl 10(%esi),%eax
mov %eax,0x9d5a28
mov 12(%esi),%ax
mov %ax,0x4aee00
mov 14(%esi),%ax
mov %ax,0x83a402
mov %ax,0x6e5b38
add $16,%esi
mov $0x805df0,%edi
mov $(15*224/4),%ecx
rep movsl
mov $0x67fe10,%edi
mov $(15*1744/4),%ecx
rep movsl
mov $0x71b600,%edi
mov $260,%ecx
rep movsl
push $0
call *0x4c1ae4
add $4,%esp
dump 0x66ccf0,2
dump 0x668910,2
dump 0x4af798,8
dump 0x9e2d80,4
dump 0x671a20,64*42
dump 0x773410,38
targets
# Supply the outgoing records as the next turn's messages, player
# one, team zero. Keep command and payload bytes from the original.
mov 0x181008,%ebx
mov $0x79fdf0,%edi
copy:
cmp 0x66ccf0,%bx
je execute
imul $42,%ebx,%esi
add $0x671a20,%esi
movzbl (%esi),%eax
or $0x100,%eax
stosl
add $2,%esi
mov $19,%ecx
rep movsw
add $2,%edi
incw 0x66d910
inc %ebx
and $63,%ebx
jmp copy
execute:
mov $0x445930,%eax
call *%eax
dump 0x71667c,2
dump 0x66d910,2
dump 0x79fdf0,64*44
targets
decl 0x181000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

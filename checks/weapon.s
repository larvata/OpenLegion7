.code32
cli
cld
mov $0x3ff000,%esp
.macro dump addr,count
mov $\addr,%esi
mov $\count,%ecx
call trace_bytes
.endm
.irp addr,0x668ccc,0x803c40,0x4aee00,0x71667c,0x6e5b38
movw $1,\addr
.endr
.irp addr,0x83a402,0x507484,0x4d85a0,0x6e5a60
movw $0,\addr
.endr
movw $40,0x7168ce
movw $30,0x71693e
movw $20,0x80315c
movw $15,0x7166a4
movl $2,0x90aad4
dump 0x180000,4
next:
xor %eax,%eax
.irp addr,0x4af798,0x4af79c,0x9e2d80,0x92ab58,0x909500,0x773400
mov %eax,\addr
.endr
movw $17,0x6dd174
mov %ax,0x507474
mov %ax,0x66ccf0
mov %ax,0x6e75c0+2*0x2ef4
mov $0x71b600,%edi
mov $(24*260),%ecx
rep stosl
mov $0x4f7358,%edi
mov $16384,%ecx
rep stosl
mov $0x671a20,%edi
mov $42,%ecx
rep stosl
mov $0x773410,%edi
mov $19,%ecx
rep stosw
mov $0x90a5c0,%edi
mov $256,%ecx
rep stosl
mov $0x9e3bc0,%edi
mov $8,%ecx
mov $-1,%eax
rep stosl
movw $-1,0x804310
movl $7,0x9dbbd4
mov 0x180004,%esi
push %esi
mov $(32+2*1744+224),%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
mov %esi,%ebx
mov (%esi),%eax
mov %eax,0x4d97f0
and $1023,%eax
mov %eax,0x9d49c0
mov %eax,0x90a27c
mov 4(%esi),%eax
mov %eax,0x6df3b0
mov 8(%esi),%eax
mov %eax,0x4afbe8
mov 14(%esi),%ax
mov %ax,0x6df0f8
movzwl 20(%esi),%eax
mov $0x6cc940,%edi
mov $100,%ecx
rep stosl
movzwl 22(%esi),%eax
mov %eax,0x9d6344
mov 24(%esi),%al
mov $0x8352f0,%edi
mov $16384,%ecx
rep stosb
mov 26(%esi),%al
mov %al,0x8352f0+51*128+39
mov 28(%esi),%al
mov %al,0x6d3920+51*128+39
add $32,%esi
mov $0x67fe10,%edi
mov $(2*1744/4),%ecx
rep movsl
mov $0x805df0,%edi
mov $56,%ecx
rep movsl
cmpw $0,12(%ebx)
jne 1f
movswl 18(%ebx),%eax
push %eax
movswl 16(%ebx),%eax
push %eax
push $0
mov $0x43efb0,%eax
call *%eax
add $12,%esp
jmp 2f
1:
push $0
mov $0x454d20,%eax
call *%eax
add $4,%esp
2:
.irp addr,0x4d97f0,0x9d49c0,0x90a27c,0x4afbe8,0x4af798,0x4af79c,0x9e2d80,0x9dbbd4,0x92ab58
dump \addr,4
.endr
.irp addr,0x6e75c0+2*0x2ef4,0x804310,0x66ccf0,0x507474,0x6dd174
dump \addr,2
.endr
dump 0x9e3bc0,32
dump 0x6cc940,400
dump 0x671a20,168
dump 0x773410,38
dump 0x90a5c0,1024
dump 0x67fe10,2*1744
dump 0x805df0,224
dump 0x71b600,24*1040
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

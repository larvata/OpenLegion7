.code32
cli
cld
mov $0x3ff000,%esp
.macro dump addr,count
mov $\addr,%esi
mov $\count,%ecx
call trace_bytes
.endm
.macro fill addr,count,value=0
mov $\addr,%edi
mov $\count,%ecx
mov $\value,%al
rep stosb
.endm
.set cell,48*128+39
movw $1,0x668ccc
movw $1,0x75ba10
movw $1,0x803c40
movw $2,0x834f88
movw $3,0x803c48
movw $4,0x6df0f8
movw $0,0x4d85a0
movw $0,0x5474a8
movw $0,0x507484
movw $0,0x6e5a60
movw $30,0x71693e
movw $20,0x80315c
movw $15,0x7166a4
movl $0x00646552,0x78b7f0
movl $0x006e7553,0x78b870
dump 0x180000,4
next:
.irp addr,0x668cf0,0x70e620
fill \addr,16384
.endr
fill 0x78bdd0,16384,2
fill 0x8464f0,16384,2
fill 0x8352f0,16384,3
fill 0x773450,32768
fill 0x71b600,32*1040
fill 0x4e7358,1024
fill 0x671a20,168
fill 0x773410,38
fill 0x834a80,1280
fill 0x852b20,1280,255
fill 0x716d70,16,255
fill 0x85e7d0,16
fill 0x77b490,16
fill 0x9e3bc0,32
fill 0x719fb0,32
fill 0x90a5c0,1024
fill 0x66d1a0,512
fill 0x909590,3200
mov $0x672d80,%edi
mov $16384,%ecx
mov $7,%eax
rep stosw
.irp addr,0x4af798,0x4af79c,0x9e2d80,0x773400,0x9d5a44,0x92ab58,0x909500,0x4af814
movl $0,\addr
.endr
movl $123,0x7733f8
.irp addr,0x507488,0x66ccf0,0x668910,0x4c1dac,0x83a3f0,0x8350e0,0x859526,0x83a3f2
movw $0,\addr
.endr
movw $8,0x834f80
movw $-1,0x804310
movw $2,0x83a402
mov 0x180004,%esi
push %esi
mov $(40+224*3),%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
mov %esi,%ebx
mov (%esi),%eax
mov %eax,0x4d97f0
mov %eax,0x6df3b0
and $1023,%eax
mov %eax,0x9d49c0
mov %eax,0x90a27c
movzwl 8(%esi),%edx
mov 24(%esi),%ax
mov %ax,0x85e7d0(,%edx,2)
mov 26(%esi),%ax
cmp $1,%ax
jne 1f
mov %ax,0x716d70(,%edx,2)
1:
imul $80,%edx,%ecx
movzwl 6(%esi),%eax
add %eax,%ecx
movw $1,0x852b20(,%ecx,2)
movw $3,0x834a80(,%ecx,2)
mov 12(%esi),%ax
mov %ax,0x70db34
mov 14(%esi),%ax
mov %ax,0x5474a0
movzwl 16(%esi),%eax
mov %eax,0x83e4d0
mov 18(%esi),%ax
mov %ax,0x71667c
mov 20(%esi),%ax
mov %ax,0x7168ce
mov 36(%esi),%ax
mov %ax,0x8464ec
mov 38(%esi),%ax
mov %ax,0x4aee00
mov 32(%esi),%ax
mov %ax,0x773450+2*cell
mov 34(%esi),%ax
.irp n,-1,1,-128,128
mov %ax,0x773450+2*(cell+\n)
.endr
movzwl 30(%esi),%edx
mov $200,%ecx
sub %edx,%ecx
lea 0x9098b0(,%edx,4),%edi
mov $9999,%eax
rep stosl
add $40,%esi
mov $0x805df0,%edi
mov $(224*3/4),%ecx
rep movsl
mov 0x805df0+224+36,%ecx
.irp n,0,1,2
movw $(6+\n),0x773450+2*(cell+128*\n)(,%ecx,2)
.endr
push $1
movzwl 4(%ebx),%eax
mov $0x4207a0,%edx
test %eax,%eax
je 2f
mov $0x420240,%edx
cmp $1,%eax
je 2f
mov $0x42ccc0,%edx
2:
call *%edx
add $4,%esp
.irp addr,0x4d97f0,0x9d49c0,0x90a27c,0x4af798,0x4af79c,0x9e2d80,0x773400,0x7733f8,0x9d5a44,0x92ab58,0x909500
dump \addr,4
.endr
.irp addr,0x507488,0x66ccf0,0x668910,0x4c1dac,0x83a3f0,0x8350e0,0x859526,0x834f80,0x804310,0x83a402,0x83a3f2,0x8464ec
dump \addr,2
.endr
dump 0x719fb0,32
dump 0x9e3bc0,32
dump 0x4e7358,1024
dump 0x671a20,168
dump 0x773410,38
dump 0x90a5c0,1024
dump 0x66d1a0,512
dump 0x805df0,224*3
dump 0x71b600,32*1040
dump 0x834a80,1280
dump 0x852b20,1280
dump 0x716d70,16
dump 0x85e7d0,16
dump 0x77b490,16
dump 0x909590,3200
dump 0x773450,32768
dump 0x672d80,32768
.irp addr,0x8352f0,0x8464f0,0x78bdd0,0x668cf0,0x70e620
dump \addr,16384
.endr
decl 0x180000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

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
.set b,0x805df0+224
.set draws,0x200000
movw $1,0x668ccc
movw $1,0x75ba10
movw $1,0x803c40
movw $2,0x834f88
movw $1,0x4aee00
movw $1,0x71667c
movw $3,0x803c48
movw $0,0x4d85a0
movw $0,0x507484
movw $0,0x6e5a60
movw $30,0x71693e
movw $20,0x80315c
movw $15,0x7166a4
movw $11,0x85e76a
movw $21,0x85e768
movw $1,0x6df144
movl $0x1300000,0x6dd274
movl $0x1400000,0x71b320
movl $draws,0x4d7dd4
.irp team,1,2
movw $39,0x773440+2*\team
movw $58,0x77b460+2*\team
movw $42,0x77b470+2*\team
movw $63,0x77b480+2*\team
.endr
dump 0x180000,4
next:
.irp addr,0x668cf0,0x70e620,0x67bd90
fill \addr,16384
.endr
fill 0x7fbe50,16384,0x5b
fill 0x8464f0,16384,2
fill 0x8352f0,16384,1
fill 0x773450,32768,0x27
fill 0x672d80,32768,7
fill 0x67fe10,1744
fill 0x6df1b0,500
fill 0x71b600,1040
fill draws,64
fill 0x671a20,84
fill 0x773410,38
fill 0x834a80,1280
fill 0x852b20,1280,255
fill 0x716d70,16,255
fill 0x85e7d0,16,2
movw $-1,0x804310
movw $2,0x83a402
movw $0x2222,0x9d59f0
movl $0x76544321,0x9d5a40
.irp addr,0x507488,0x66ccf0,0x668910,0x4c1dac,0x83a400,0x773408,0x805a54,0x6e5b38
movw $0,\addr
.endr
.irp addr,0x4af798,0x4af79c,0x9e2d80
movl $0,\addr
.endr
movl $-1,0x4b5650
movl $-1,0x4b5bb0
movl $-1,0x4b5bb4
mov 0x180004,%esi
push %esi
mov $(24+224),%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
mov (%esi),%eax
mov %eax,0x71b5f4
mov 4(%esi),%ax
mov %ax,0x8351d0
mov 6(%esi),%ax
mov %ax,0x6df0f8
mov 8(%esi),%ax
mov %ax,0x7733fe
mov 10(%esi),%ax
mov %ax,0x852b14
mov 12(%esi),%ax
mov %ax,0x7168ce
mov 14(%esi),%al
mov $0x6d3920,%edi
mov $16384,%ecx
rep stosb
.irp offset,16,18,20,22
movzwl \offset(%esi),%eax
movb $3,0x67bd90(%eax)
.endr
add $24,%esi
mov $b,%edi
mov $56,%ecx
rep movsl
mov b,%ebx
movl $500,0x834a00(,%ebx,4)
cmpl $1,b+4
jne 1f
.irp offset,0,-1,-127,128,129
movb $2,0x8352f0+48*128+39+\offset
.endr
1:
push $1
call *b+148
add $4,%esp
dump b,224
mov 0x834a00(,%ebx,4),%eax
call trace_dword
.irp addr,0x9d59f0,0x804310,0x83a402,0x66ccf0,0x4c1dac,0x83a400,0x773408,0x805a54,0x6e5b38
dump \addr,2
.endr
dump 0x9d5a40,4
dump 0x4b5650,4
dump 0x67fe10,1744
dump 0x6df1b0,500
dump 0x71b600,1040
dump draws+4,60
dump 0x671a20,84
dump 0x773410,38
dump 0x773450,32768
dump 0x672d80,32768
.irp addr,0x8352f0,0x8464f0,0x67bd90,0x7fbe50,0x668cf0,0x70e620
dump \addr,16384
.endr
decl 0x180000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

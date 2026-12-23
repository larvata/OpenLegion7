.code32
cli
cld
mov $0x3ff000,%esp
mov $0x492b70,%eax
call *%eax
movl $11,0x71b320
movl $12,0x78fdd0
movl $13,0x79fde0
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
.set colours,0x18c000
movl $colours,0x66cd44
movw $1,0x668ccc
movw $1,0x75ba10
movw $1,0x4aee00
movw $2,0x834f88
movw $3,0x803c48
movw $4,0x6df0f8
movw $0,0x4d85a0
movw $0,0x5474a8
movw $0,0x507484
movw $0,0x6e5a60
movw $40,0x7168ce
movw $30,0x71693e
movw $20,0x80315c
movw $15,0x7166a4
movw $1,0x6df144
movl $0x00646552,0x78b7f0
movl $0x006e7553,0x78b870
movl $1,0x835264
movl $4,0x835268
movl $1,0x5bcd74
fill 0x70db80,46,7
fill 0x83a350,88,10
fill 0x6e0e80,16384,99
dump 0x180000,4
next:
.irp addr,0x668cf0,0x70e620,0x66da10,0x6d3920,0x85a760,0x78bdd0,0x8464f0
fill \addr,16384
.endr
fill 0x8352f0,16384,1
fill 0x773450,32768
fill 0x9014a0,32768,255
movw $1,0x9014a0
movw $2,0x9014a0+32766
mov $0x672d80,%edi
mov $16384,%ecx
mov $247,%eax
rep stosw
fill colours,768,127
fill 0x67fe10,1744*180
fill 0x71b600,24*1040
fill 0x671a20,42*12
fill 0x773410,38
fill 0x79fdf0,44
fill 0x4dd968,512
fill 0x90a5c0,1024
fill 0x66d1a0,512
fill 0x6df1b0,500
fill 0x5bbd40,96
fill 0x5bdbf0,1600
movl $0x5bdbf0,0x665680
mov $0x5bdbf0,%edi
.rept 15
lea 100(%edi),%eax
mov %eax,(%edi)
mov %eax,%edi
.endr
fill 0x8750d0,14
fill 0x75ba20,128,17
fill 0x6df160,80,255
fill 0x716d70,16,255
fill 0x85e7d0,16
fill 0x77b490,16
fill 0x804700,16
fill 0x834a80,1280
fill 0x852b20,1280,255
fill 0x754fb0,1280
fill 0x6683f0,1280
fill 0x9e3bc0,32,255
.irp addr,0x9d5a70,0x9094c0,0x92ab00,0x90a240,0x9d62e0,0x9d49d0
fill \addr,32
.endr
movl $777,0x9d5a74
movl $222,0x9d5a78
movl $12007,0x834a04
movl $3251,0x834a08
movl $62,0x4afad8
.irp addr,0x4b5650,0x4b5bb0,0x4b5bb4
movl $-1,\addr
.endr
.irp addr,0x4af798,0x4af79c,0x9e2d80,0x4b5bb8,0x9d5a44,0x92ab58,0x909500,0x4b565c,0x4af678,0x4afbb4,0x9094b0,0x90a264,0x9d6300,0x9d6338,0x9d6334,0x909530,0x909534,0x994970,0x994974,0x90a9c8,0x9d6b5c,0x90a9c4,0x9d6b58
movl $0,\addr
.endr
.irp addr,0x66ccf0,0x668910,0x83a3f6,0x4c1dac,0x83a3f0,0x8350e0,0x859526,0x83a3f2,0x773408,0x805a54,0x6df3d4
movw $0,\addr
.endr
movw $1,0x66cd60
movw $8,0x834f80
movw $-1,0x804310
movw $4,0x83a402
movw $11,0x6e5b38
movw $1,0x66d910
movw $1,0x78bd70
movw $2,0x858514
movw $3,0x6dd208
movw $1,0x6df162
movw $2,0x6df164
mov 0x180004,%esi
mov %esi,0x180008
push %esi
mov $(28+12*1744+5*224),%ecx
testw $0x8000,4(%esi)
jz 9f
add $32,%ecx
9:
call trace_bytes
mov %esi,0x180004
pop %esi
mov (%esi),%eax
mov %eax,0x4d97f0
mov %eax,0x6df3b0
and $1023,%eax
mov %eax,0x9d49c0
mov %eax,0x90a27c
mov 6(%esi),%ax
mov %ax,0x803c40
testw $0x8000,4(%esi)
jnz no_card
movzwl 8(%esi),%edx
movzwl 12(%esi),%ecx
lea (%ecx,%edx,8),%eax
mov 4(%esi),%bx
mov %bx,0x75ba20(,%eax,2)
movl $0x1010b,0x79fdf0
shl $12,%ecx
add $900,%bx
or %cx,%bx
mov %bx,0x79fdf4
shl $12,%edx
or $1,%edx
mov %dx,0x79fdf6
no_card:
movzwl 14(%esi),%eax
mov %eax,0x6cc850
movzwl 10(%esi),%edx
mov 16(%esi),%ax
mov %ax,0x716d70(,%edx,2)
movw $3,0x85e7d0(,%edx,2)
imul $80,%edx,%ecx
movzwl 24(%esi),%eax
add %eax,%ecx
movw $1,0x834a80(,%ecx,2)
movw $1,0x852b20(,%ecx,2)
mov 18(%esi),%ax
mov %ax,0x804700(,%edx,2)
mov 22(%esi),%ax
mov %ax,0x6df160
movzwl 26(%esi),%eax
mov %eax,0x92ab58
cmpw $0,20(%esi)
je 1f
push %esi
movw $1,0x83a3f0
mov $0x864640,%esi
mov $0x66d1a0,%edi
mov $80,%ecx
rep movsb
pop %esi
1:
add $28,%esi
mov $0x67fe10,%edi
mov $(1744*12),%ecx
rep movsb
mov $0x805df0,%edi
mov $(224*5),%ecx
rep movsb
mov 0x67fe10+1744+24,%eax
mov 0x67fe10+1744+28,%ecx
sar $21,%eax
sar $21,%ecx
shl $7,%eax
movb $2,0x6d3920(%eax,%ecx)
mov 0x180008,%ebx
testw $0x8000,4(%ebx)
jnz pickup
mov $0x445930,%eax
call *%eax
jmp results

pickup:
mov %esi,%ebp
mov $0x492bd0,%eax
call *%eax
movw $0,0x85e76a
movw $0,0x85e768
movl $5,0x4af8fc
movl $0x1111,0x4b9d48
movzwl 10(%ebx),%edx
mov 18(%ebp),%ax
mov %ax,0x85e7d0(,%edx,2)
movzwl 28(%ebp),%eax
mov %eax,0x92ab30(,%edx,4)
mov 6(%ebp),%ax
mov %ax,0x70db34
mov 10(%ebp),%ax
mov %ax,0x71667c
mov 14(%ebp),%ax
mov %ax,0x6df0f8
movzwl (%ebp),%eax
movzwl 2(%ebp),%ecx
shr $5,%eax
shr $5,%ecx
shl $7,%eax
add %ecx,%eax
mov 8(%ebp),%cl
mov %cl,0x8352f0(%eax)
mov 16(%ebp),%cl
mov %cl,0x66da10(%eax)
movw $255,0x672d80
movb $3,0x66da10+8
movzwl 20(%ebp),%ecx
cmp $5,%ecx
jae 5f
lea (%ecx,%edx,8),%ecx
movw $-1,0x75ba20(,%ecx,2)
5:
.irp addr,0x6dd2a0,0x719f90,0x6dd180,0x8046d0,0x66d8f0
fill \addr,16
mov 22(%ebp),%ax
mov %ax,\addr(,%edx,2)
.endr
fill 0x7533e0,32
movzwl 4(%ebx),%eax
and $0x7fff,%eax
push %eax
push $-1
push 2(%ebp)
push 0(%ebp)
push $1
push $27
mov $0x429de0,%eax
call *%eax
add $24,%esp
.irp pair,4,12,24,26
movzwl \pair(%ebp),%eax
.if \pair == 4
mov %eax,0x71b638
.elseif \pair == 12
mov %eax,0x71b688
.elseif \pair == 24
mov %eax,0x71b65c
.else
mov %eax,0x71b630
.endif
.endr
mov $0x45b430,%eax
call *%eax
cmpl $0,0x71b600
je 1f
push $0
call *0x71b6a0
add $4,%esp
1:
dump 0x4af8fc,4
dump 0x4b9d48,4
dump 0x7533e0,32
.irp addr,0x6dd2a0,0x719f90,0x6dd180,0x8046d0,0x66d8f0
dump \addr,16
.endr
mov $0xa580c4,%esi
imul $28,(%esi),%ecx
add $4,%ecx
call trace_bytes
results:
.irp addr,0x4d97f0,0x9d49c0,0x90a27c,0x4af798,0x4af79c,0x9e2d80,0x4b5650,0x665680,0x9d5a44,0x92ab58,0x909500,0x4b565c,0x4af678,0x4afbb4,0x9094b0,0x90a264,0x9d6300,0x9d6338,0x9d6334,0x909530,0x909534,0x994970,0x994974,0x90a9c8,0x9d6b5c,0x90a9c4,0x9d6b58,0x4afad8
dump \addr,4
.endr
.irp addr,0x66ccf0,0x668910,0x83a3f6,0x4c1dac,0x83a3f0,0x8350e0,0x859526,0x834f80,0x804310,0x83a402,0x83a3f2,0x6e5b38,0x71667c,0x78bd70,0x858514,0x6dd208,0x773408,0x805a54,0x6df3d4,0x66cd60
dump \addr,2
.endr
dump 0x79fdf0,44
dump 0x671a20,42*12
dump 0x773410,38
dump 0x4dd968,512
dump 0x90a5c0,1024
dump 0x66d1a0,512
dump 0x6df1b0,500
dump colours,768
dump 0x75ba20,128
dump 0x6df160,80
.irp addr,0x834a00,0x9e3bc0,0x9d5a70,0x9094c0,0x92ab00,0x90a240,0x9d62e0,0x9d49d0
dump \addr,32
.endr
dump 0x5bbd40,96
dump 0x5bdbf0,1600
dump 0x8750d0,14
dump 0x805df0,224*5
dump 0x67fe10,1744*12
cmpw $178,0x6e5b38
jne 2f
dump 0x67fe10+1744*12,1744*168
2:
dump 0x71b600,1040*24
dump 0x716d70,16
dump 0x85e7d0,16
dump 0x77b490,16
.irp addr,0x834a80,0x852b20,0x754fb0,0x6683f0
dump \addr,1280
.endr
dump 0x9014a0,32768
dump 0x773450,32768
dump 0x672d80,32768
.irp addr,0x8352f0,0x8464f0,0x78bdd0,0x668cf0,0x70e620,0x66da10,0x6d3920,0x85a760
dump \addr,16384
.endr
decl 0x180000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

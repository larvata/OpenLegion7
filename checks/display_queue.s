.code32
cli
cld
fninit
mov $0x3ff000,%esp
.macro dump addr,count
mov $\addr,%esi
mov $\count,%ecx
call trace_bytes
.endm
.set desc,0x190000
.set sprite,0x195000
.set pairs,0x1a0000
.set tiles,0x1e0000
.set palette,0x1f0000
.set pixels,0x2000000
# Give the descriptor its own RGB table and distinct packed-pair table.
movb $0xb8,0x49c970
movl $pairs,0x49c971
movb $0xc3,0x49c975
push $0x1f
push $0x7e0
push $0xf800
push $0x199000
mov $desc,%ecx
mov $0x4975f0,%eax
call *%eax
movl $palette,desc+0x34
movl $pairs,desc+0x38
movl $desc,0x4d8a24
movl $pixels,desc
movl $640,desc+4
movl $480,desc+8
movl $0,desc+0x3a64
movl $0x7bef7bef,0x4d8a98
movw $1,0x803c40
movw $1,0x6df144
movw $1,0x6df14a
movw $1,0x6df14e
movl $1,0x54c680
movl $1,0x4d97f0
dump 0x180000,4
dump palette,8192
dump pairs,262144
dump tiles,35088
dump sprite,256
dump 0x773450,32768
dump 0x8464f0,16384
dump 0x672d80,32768
dump 0x85a760,16384

next:
mov 0x180004,%esi
mov 20(%esi),%ecx
imul $28,%ecx
add $24,%ecx
mov %esi,%ebx
call trace_bytes
mov %esi,0x180004
mov (%ebx),%eax
mov $pixels,%edi
mov $(640*480/2),%ecx
rep stosl
mov 16(%ebx),%eax
mov %eax,0x719fa4
lea 16(%ebx),%eax
push %eax
push $pixels
mov $0x496140,%eax
call *%eax
add $8,%esp
cmpl $-1,4(%ebx)
je 1f
pushl 4(%ebx)
pushl 12(%ebx)
pushl 8(%ebx)
push $sprite
mov $desc,%ecx
mov $0x49a130,%eax
call *%eax
dump desc+0x3a5c,8
dump desc+0x3a68,8
1:
dump desc+8,4
dump 0x55098c,8
dump 0x4d8a28,20
dump 0x4d97f0,4
dump desc+0xa5c,4096
dump desc+0x1a5c,8192
dump pixels,640*480*2
decl 0x180000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

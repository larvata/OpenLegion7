.code32
cli
cld
mov $0x3ff000,%esp
mov $0x492b70,%eax
call *%eax
movw $-1,0x83a402
movw $-1,0x6e5b38
movw $-1,0x66d418
movw $0,0x4d85a0
movw $0,0x5474a8
movw $30,0x71693e
movw $20,0x80315c
movw $15,0x7166a4
movw $16,0x85e76a
movw $4,0x85e768
movl $109,0x7166b8
movl $110,0x7fbe40
movl $111,0x804060
movb $64,0x8352f0+128*50+38
.macro create type,x,y
push $-1
push $-1
push $\y
push $\x
push $2
push $\type
mov $0x429de0,%eax
call *%eax
add $24,%esp
.endm
.macro dump base,count
mov $\base,%esi
mov $\count,%ecx
call trace_bytes
.endm
dump 0x180000,4
movl $0x181000,0x180004
next:
movw $-1,0x804310
movw $0,0x6dd174
mov 0x180004,%esi
push %esi
mov $8,%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
lodsw
mov %ax,0x70db34
lodsw
mov %ax,0x5474a0
and $1,%eax
mov %eax,0x4af814
lodsw
mov %ax,0x7168ce
movzwl (%esi),%eax
mov %eax,0x9d49c0
xor %eax,%eax
mov $0x71b600,%edi
mov $(16*1040/4),%ecx
rep stosl
.irp addr,0x668cf0,0x70e620
mov $\addr,%edi
mov $4096,%ecx
rep stosl
.endr
create 0,1550,1192
create 1,1568,1216
create 12,1504,1216
create 30,1488,1216
create 13,1512,1216
movl $-0x8400,0x71b640+4*1040
movl $0x12000,0x71b644+4*1040
create 14,1512,1232
create 36,1520,1248
create 32,1506,1158
movl $150,0x71b640+7*1040
create 32,1552,953
create 32,1569,958
cmpw $3,0x70db34
jne 1f
create 35,1600,1216
create 39,1600,1216
1:
mov $0x3fe000,%ebp
movl $0,0x180008
frame:
mov 0x180008,%eax
and $7,%eax
mov %ax,0x6df0f8
mov $0x492bd0,%eax
call *%eax
mov $0x45b430,%eax
call *%eax
movw $0,0x77b4d8
mov $0x42de70,%eax
call *%eax
xor %esi,%esi
mov $0x4189e9,%eax
call *%eax
dump 0x9d49c0,4
dump 0x804310,2
dump 0x6dd174,2
dump 0x77b4d8,2
mov $0xa580c4,%esi
imul $28,(%esi),%ecx
add $4,%ecx
call trace_bytes
dump 0x71b600,16*1040
mov 0x180008,%eax
and $7,%eax
jne 1f
dump 0x668cf0,16384
dump 0x70e620,16384
1:
incl 0x180008
cmpl $80,0x180008
jb frame
decl 0x180000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

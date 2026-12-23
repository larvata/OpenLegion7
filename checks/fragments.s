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
mov $0x8352f0,%edi
mov $0x01010101,%eax
mov $4096,%ecx
rep stosl
movb $0,0x8352f0+128*50+38
movl $111,0x859530
movl $112,0x859534
movl $113,0x859538
movl $114,0x85953c
movl $115,0x859540
movl $116,0x859544
movl $117,0x859548
movl $118,0x85954c
movl $119,0x716650
movl $120,0x6df3d0
movl $121,0x80342c
movl $122,0x7ffe80
movl $123,0x773404
movl $124,0x77b4b0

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
movl $0x12345678,0x4d97f0
movl $0,0x4d8a30
movl $0,0x4b652c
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
mov $(64*1040/4),%ecx
rep stosl
.irp addr,0x668cf0,0x70e620
mov $\addr,%edi
mov $4096,%ecx
rep stosl
.endr
create 6,1488,1216
create 5,1506,1222
create 7,1524,1228
create 22,1542,1234
create 23,1560,1216
create 24,1578,1222
create 25,1596,1228
create 21,1614,1234
create 9,1632,1216
create 8,1650,1222
create 10,1668,1228
create 37,1686,1234
create 37,1704,1216
create 37,1722,1222
create 37,1740,1228
mov $0x3fe000,%ebp
movl $0,0x180008
frame:
mov 0x180008,%eax
mov %eax,0x6df3b0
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
dump 0x4d97f0,4
dump 0x4d8a30,4
dump 0x4b652c,4
dump 0x804310,2
dump 0x6dd174,2
dump 0x77b4d8,2
mov $0xa580c4,%esi
imul $28,(%esi),%ecx
add $4,%ecx
call trace_bytes
dump 0x71b600,64*1040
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

# Type 37 at the east edge can test a sprite pointer as terrain.
# Read each byte of METAL3 and the eight flag addresses independently.
movl $0x2400101,0x839300
mov $0x839310,%edi
mov $8,%ecx
mov $0x2410204,%eax
1:
stosl
add $0x10103,%eax
loop 1b
movw $0,0x804310
movw $5,0x6df0f8
movl $0,0x6df3b0
movl $0x839300,0x18000c
edge:
mov $0x71b600,%edi
mov $260,%ecx
xor %eax,%eax
rep stosl
movl $1,0x71b600
movl $37,0x71b604
movl $0xffc0000,0x71b610
mov 0x18000c,%eax
sub $0x8392f1,%eax
shl $21,%eax
mov %eax,0x71b614
movl $3,0x71b658
movl $1,0x71b65c
movl $4,0x71b688
movl $0x45eea0,0x71b69c
mov $0x45b430,%eax
call *%eax
mov 0x18000c,%esi
mov $1,%ecx
call trace_bytes
dump 0x71b600,1040
incl 0x18000c
cmpl $0x839304,0x18000c
jne 1f
movl $0x839310,0x18000c
1:
cmpl $0x839330,0x18000c
jb edge
jmp trace_finish
.include "trace_buffer.inc"

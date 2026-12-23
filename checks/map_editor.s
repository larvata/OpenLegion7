.code32
base:
cli
cld
mov $0x3ff000,%esp
.macro dump addr,count
mov $\addr,%esi
mov $\count,%ecx
call trace_bytes
.endm
.macro hook addr,handler
movb $0xe9,\addr
movl $(0x100020+\handler-base-\addr-5),\addr+1
.endm
hook 0x49c410,open
hook 0x49d090,write
hook 0x49c980,read
hook 0x49c330,close
hook 0x408360,read_layer
movl $(0x100020+cursor-base),0xac45bc
movl $(0x100020+peek-base),0xac45fc
movl $(0x100020+sleep-base),0xac4490
movl $0xa580c0,0x4d7dd4
movl $0x150000,0x803430
movl $0x160000,0x6683e0
movl $0x170000,0x859520
movw $1,0x668ccc
movw $1,0x75ba10
movw $1,0x803c40
movw $5,0x7168ce
movw $6,0x71693e
movw $17,0x80315c
movw $13,0x7166a4
movw $12,0x85e76a
movw $19,0x85e768
movw $0,0x50747c
movw $1,0x7ffe50
movw $768,0x6cdf6e
movb $64,0x6d77ce
movl $1,0x4d97f0
movl $0,0x4d7de0
dump 0x180000,4
# Original pointer bytes before 0x4110ea..0x411168 and 0x411ed2.
dump 0x839300,4
dump 0x839310,32
next:
mov 0x180004,%esi
push %esi
mov $24,%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
.irp addr,0x66d3f0,0x66d3f2,0x66cd84,0x66d3f4,0x754fa0,0x716632,0x803154
lodsw
mov %ax,\addr
.endr
xor %eax,%eax
mov $0x71b3e0,%edi
mov $128,%ecx
rep stosl
mov %eax,0xa580c4
mov %eax,0x6df3d4
mov %eax,0x180010
mov %eax,0x180014
movzwl (%esi),%ecx
add $2,%esi
jecxz 2f
1: lodsw
movw $1,0x71b3e0(,%eax,2)
loop 1b
2: mov $0x4368a0,%eax
call *%eax
# Each CRT write is represented by a filename and complete contents.
xor %eax,%eax
call trace_dword
.irp addr,0x4b65e8,0x4b65ec,0x4b65f8,0x4b65fc,0x4b6600,0x4b6604,0x4b6608,0x4b660c,0x4b6610,0x4b6614,0x4b6618,0x4b661c,0x4b6620,0x4b6624,0x4b6628,0x4b662c,0x4b6630,0x4b6634,0x4b6638
dump \addr,2
.endr
.irp addr,0x7168ce,0x71693e,0x859528,0x85952a,0x754f74,0x716676,0x6dd270,0x753410,0x6dd17c,0x7ffe50,0x6df3d4,0x83a3f2,0x67fdbc,0x773408,0x805a54,0x79fde4,0x50747c,0x7733fe
dump \addr,2
.endr
.irp addr,0x4b5b3c,0x4b5b40,0x66cdac,0x4d97f0,0x90a27c,0x9d49c0,0x180010,0x180014,0x7533c8
dump \addr,4
.endr
dump 0x71b3e0,512
dump 0x6df1b0,500
dump 0x4dc680,3200
dump 0x4df400,3200
dump 0x4dd360,800
dump 0x4e0588,800
dump 0x4dc178,800
dump 0x6ce130,0x57e4
dump 0x6d7990,0x57e4
dump 0x6dd1a0,100
dump 0x6d7920,100
dump 0x773450,32768
dump 0x83e4e0,32768
dump 0x8352f0,16384
dump 0x67bd90,16384
dump 0x6df710,6000
dump 0x6e5c50,6000
dump 0x6e4e80,3000
dump 0x6d3920,16384
dump 0x7f7e30,16384
dump 0x7fbe50,16384
dump 0x668cf0,16384
dump 0x70e620,16384
dump 0x6cc180,1744
.irp addr,0x9e5000,0x9e3c00
dump \addr,0x1400
.endr
.irp addr,0x9d93d0,0x9de410,0x9d6bd0,0x9dbc00
dump \addr,0x2800
.endr
mov $0xa580c4,%esi
imul $28,(%esi),%ecx
add $4,%ecx
call trace_bytes
decl 0x180000
jnz next
jmp trace_finish

open:
mov 4(%esp),%eax
mov %eax,0x180020
mov 8(%esp),%eax
mov %eax,0x180024
movl $0x1b0000,0x180028
mov $1,%eax
ret
write:
push %esi
push %edi
mov 12(%esp),%esi
mov 0x180028,%edi
mov 16(%esp),%ecx
mov 20(%esp),%eax
imul %eax,%ecx
rep movsb
mov %edi,0x180028
pop %edi
pop %esi
ret
read:
push %esi
push %edi
mov 12(%esp),%edi
mov 0x180028,%esi
mov 16(%esp),%ecx
mov 20(%esp),%eax
imul %eax,%ecx
rep movsb
mov %esi,0x180028
pop %edi
pop %esi
ret
close:
push %esi
mov 0x180024,%eax
cmpb $119,(%eax)
jne 2f
mov 0x180020,%esi
xor %eax,%eax
1: inc %eax
cmpb $0,(%esi,%eax)
jne 1b
call trace_dword
mov %eax,%ecx
call trace_bytes
mov 0x180028,%eax
sub $0x1b0000,%eax
call trace_dword
mov %eax,%ecx
mov $0x1b0000,%esi
call trace_bytes
2: pop %esi
xor %eax,%eax
ret
read_layer:
push %esi
push %edi
mov 0x180008,%esi
mov 16(%esp),%edi
lodsl
mov %eax,%ecx
rep movsb
mov %esi,0x180008
pop %edi
pop %esi
ret
peek:
incl 0x180010
xor %eax,%eax
ret $20
sleep:
mov 4(%esp),%eax
add %eax,0x180014
ret $4
cursor:
mov 4(%esp),%eax
movl $0,(%eax)
movl $0,4(%eax)
mov $1,%eax
ret $4
.include "trace_buffer.inc"

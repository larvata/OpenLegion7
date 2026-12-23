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
.irp addr,0x668ccc,0x803c40,0x4aee00,0x6e5b38
movw $1,\addr
.endr
.irp addr,0x83a402,0x507484,0x4d85a0,0x6e5a60
movw $0,\addr
.endr
movw $40,0x7168ce
movw $30,0x71693e
movw $20,0x80315c
movw $15,0x7166a4
# Keep 0x416e20 and 0x46f6b0 intact. Distinct guest sample
# pointers identify the two loads at the entry to the mixer.
movw $1,0x4d85a0
movl $1,0x4c4620
movl $1,0x4c462c
movl $0x1c0300,0x85959c
movl $0x1c3900,0x859674
movb $0xe9,0x489a5b
movl $(0x100020+voice-base-0x489a60),0x489a5c
dump 0x180000,4
next:
xor %eax,%eax
.irp addr,0x4af798,0x4af79c,0x9e2d80
mov %eax,\addr
.endr
mov %ax,0x66ccf0
mov $0x71b600,%edi
mov $(8*260),%ecx
rep stosl
mov $0x6d3920,%edi
mov $4096,%ecx
rep stosl
mov $0x773450,%edi
mov $8192,%ecx
rep stosl
mov $0x671a20,%edi
mov $42,%ecx
rep stosl
mov $0x773410,%edi
mov $19,%ecx
rep stosw
mov $0x9e3bc0,%edi
mov $8,%ecx
mov $-1,%eax
rep stosl
movw $-1,0x804310
mov 0x180004,%esi
push %esi
mov $(24+3*1744),%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
mov (%esi),%eax
mov %eax,0x4d97f0
and $1023,%eax
mov %eax,0x9d49c0
mov %eax,0x90a27c
mov 4(%esi),%eax
mov %eax,0x6df3b0
movzwl 8(%esi),%eax
push %eax
mov 10(%esi),%ax
mov %ax,0x71667c
mov 12(%esi),%ax
mov %ax,0x6df0f8
movzwl 14(%esi),%eax
mov 16(%esi),%cx
mov %cx,0x773450(,%eax,2)
movzwl 18(%esi),%eax
movb $2,0x6d3920(%eax)
movzwl 20(%esi),%eax
mov 22(%esi),%cl
test %cl,%cl
jz 1f
mov %cl,0x6d3920(%eax)
1:
add $24,%esi
mov $0x67fe10,%edi
mov $(3*1744/4),%ecx
rep movsl
mov $0x454690,%eax
call *%eax
add $4,%esp
.irp addr,0x4d97f0,0x9d49c0,0x90a27c,0x4af798,0x4af79c,0x9e2d80
dump \addr,4
.endr
dump 0x804310,2
dump 0x66ccf0,2
dump 0x9e3bc0,32
dump 0x180100,32
dump 0x671a20,168
dump 0x773410,38
dump 0x67fe10,3*1744
dump 0x773450,32768
dump 0x71b600,8*1040
decl 0x180000
jnz next
jmp trace_finish
voice:
mov 4(%esp),%ecx
mov 8(%esp),%eax
shr $8,%eax
mov %al,0x180100(,%ecx,4)
mov 16(%esp),%al
mov %al,0x180101(,%ecx,4)
mov 20(%esp),%al
mov %al,0x180102(,%ecx,4)
ret
.include "trace_buffer.inc"

.code32
cli
cld
mov $0x3ff000,%esp
.macro dump addr,count
mov $\addr,%esi
mov $\count,%ecx
call trace_bytes
.endm
.set desc,0x190000
.set pairs,0x1a0000
.set palette,0x1f0000
.set pixels,0x2000000
.set list,0x1ed000
.set cmd,0x1ee008
# Only malloc is replaced. Give the first allocation its separate
# palette after the constructor, before either table is used.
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
movl $desc,0x4d8a24
movl $pixels,desc
movl $1,cmd-4
movl $list,cmd
movl $7,cmd+14
movl $16,list
dump 0x180000,4
movl $0x181000,0x180004
next:
mov 0x180004,%esi
push %esi
mov $276,%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
mov 12(%esi),%eax
mov $pixels,%edi
mov $(640*480/2),%ecx
rep stosl
mov (%esi),%al
mov %al,cmd+24
movzwl 2(%esi),%eax
mov %eax,desc+8
mov 4(%esi),%eax
mov %eax,cmd+8
mov 8(%esi),%eax
mov %eax,cmd+16
mov 16(%esi),%eax
mov %ax,palette+14
mov $(pairs+4*0x107),%edi
mov $16,%ecx
fill:
mov %eax,(%edi)
add $0x07091151,%eax
add $(4*257),%edi
loop fill
add $20,%esi
mov $list+4,%edi
mov $64,%ecx
rep movsl
push $cmd-8
push $pixels
mov $0x496140,%eax
call *%eax
add $8,%esp
dump list,260
dump desc+0xa5c,4096
dump pixels,640*480*2
decl 0x180000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

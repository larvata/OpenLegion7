.code32
base:
cli
cld
mov $0x3ff000,%esp
mov %esp,%ebp
sub $256,%esp
.macro hook addr,handler
movb $0xe9,\addr
movl $(0x100020+\handler-base-\addr-5),\addr+1
.endm
hook 0x41c210,done
hook 0x49c410,open
.include "capture_stream.inc"
hook 0x49c330,close
hook 0x49d370,alloc
movb $0xc3,0x49d3f0
movl $0x182000,0x4d8a24
movl $0x183000,0x66cd44
mov 0x180000,%eax
call trace_dword
next:
movl $0x1400000,0x180010
mov 0x180004,%esi
push %esi
mov $18,%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
lodsl
mov %eax,0x50748c
lodsl
mov %eax,0x180008
.irp addr,0x4b5660,0x716632,0x803154,0x71b424,0x71b41e
lodsw
mov %ax,\addr
.endr
mov $0x41bedf,%eax
jmp *%eax
done:
xor %eax,%eax
call trace_dword
.irp addr,0x4b5660,0x71b424,0x71b41e
mov $\addr,%esi
mov $2,%ecx
call trace_bytes
.endr
decl 0x180000
jne next
jmp trace_finish

# Let the PE's inline putc share the buffer with fwrite.
open:
mov 4(%esp),%eax
mov %eax,0x18000c
mov 0x180008,%eax
test %eax,%eax
jz 1f
capture_stream 0x1200000
1: ret
close:
push %esi
mov 0x18000c,%esi
xor %eax,%eax
1: inc %eax
cmpb $0,(%esi,%eax)
jne 1b
call trace_dword
mov %eax,%ecx
call trace_bytes
mov 8(%esp),%edx
mov (%edx),%eax
sub $0x1200000,%eax
call trace_dword
mov %eax,%ecx
mov $0x1200000,%esi
call trace_bytes
pop %esi
xor %eax,%eax
ret
alloc:
mov 0x180010,%eax
mov 4(%esp),%ecx
add %ecx,0x180010
ret
.include "trace_buffer.inc"

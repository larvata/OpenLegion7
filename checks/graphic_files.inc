.include "offset_files.inc"
.include "fresh_stream.inc"
.org 896
# GetLocalTime
mov 4(%esp),%eax
.irp offset,0,4,8,12
mov 0x181200+\offset,%ecx
mov %ecx,\offset(%eax)
.endr
ret $4
.org 960
# GlobalAlloc with distinct storage for the three requests.
mov 8(%esp),%eax
cmp $768,%eax
je col
cmp $65536,%eax
je scratch
cmp $262144,%eax
jne failed
mov $0x280000,%eax
ret $8
scratch:
mov $0x270000,%eax
ret $8
col:
mov $0x1b0000,%eax
ret $8
.org 1024
# mmioOpenA
push 4(%esp)
call open_table
add $4,%esp
test %eax,%eax
jz failed
ret $12
.org 1088
# mmioRead
mov 4(%esp),%edx
mov 12(%esp),%ecx
cmp 4(%edx),%ecx
jne failed
mov %ecx,%eax
push %esi
push %edi
mov 16(%esp),%edi
mov (%edx),%esi
rep movsb
pop %edi
pop %esi
ret $12
.org 1152
xor %eax,%eax
ret $8
failed:
mov $3,%al
out %al,$0xf4
hlt


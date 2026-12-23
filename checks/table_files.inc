# Each entry contains a 32-byte filename and an MSVCRT stream.
.org 512
open_table:
push %esi
push %edi
.ifndef FILE_TABLE
.set FILE_TABLE,0x180000
.endif
mov $FILE_TABLE,%eax
1:
cmpb $0,(%eax)
je 4f
mov %eax,%esi
mov 12(%esp),%edi
2:
movb (%esi),%cl
cmpb (%edi),%cl
jne 3f
inc %esi
inc %edi
test %cl,%cl
jne 2b
add $32,%eax
pop %edi
pop %esi
ret
3:
add $64,%eax
jmp 1b
4:
xor %eax,%eax
pop %edi
pop %esi
ret

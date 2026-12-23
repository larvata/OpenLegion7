strings:
cmpl $0x4ae628,8(%esp)
je counts
cmpl $0x4ae58c,8(%esp)
jne setup_string
counts:
push %esi
push %edi
mov 24(%esp),%edi
mov 0x175000,%esi
shl $6,%esi
add $0x176000,%esi
cmpl $0x4ae58c,16(%esp)
jne 2f
add $0x2000,%esi
2:
xor %ecx,%ecx
1:
lodsb
stosb
inc %ecx
test %al,%al
jne 1b
lea -1(%ecx),%eax
pop %edi
pop %esi
ret $24

.org 768
# Return a fresh FILE for each open, including the second exptab.bin.
push 4(%esp)
call open_table
add $4,%esp
test %eax,%eax
jz missing
push %esi
push %edi
mov %eax,%esi
mov $0x181100,%edi
mov %edi,%eax
mov $8,%ecx
rep movsl
pop %edi
pop %esi
missing:
ret

# QEMU multiboot enters flat 32-bit mode. Keep stack below PE headers.
.code32
cli
cld
mov $0x3ff000, %esp
xor %eax, %eax
mov $0x4da800, %edi
mov $(0xac3b00-0x4da800), %ecx
repe scasb
jne failed
# Test the initial CRT state before the first explicit seed.
call draws
xor %esi, %esi
seed:
mov %esi, 0x180000
mov $0x450dee, %eax
call *%eax
call draws
inc %esi
cmp $3, %esi
jb seed
mov $-1, %esi
mov %esi, 0x180000
mov $0x450dee, %eax
call *%eax
call draws
mov $1, %al
out %al, $0xf4
hlt
failed:
mov $2, %al
out %al, $0xf4
hlt

draws:
mov $256, %ebx
next:
mov $0x49c540, %eax
call *%eax
call emit
mov 0x4d97f0, %eax
call emit
dec %ebx
jnz next
ret
emit:
.rept 4
out %al, $0xe9
shr $8, %eax
.endr
ret

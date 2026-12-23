.code32
cli
cld
mov $0x3ff000, %esp
# 640 x 480 RGB565 surface, format fields read by 0x497fa0.
movl $0x180000, 0x4d8a24
movl $0x200000, 0x180000
movl $640, 0x180004
movl $480, 0x180008
movl $11, 0x180010
movl $5, 0x180014
movl $5, 0x18001c
movl $6, 0x180020
movl $0, 0x180028
movl $5, 0x18002c
movl $0xade300, 0x59279c
mov $0xade000, %eax
mov $0x47543d, %edx
call *%edx
mov $0xe9, %dx
mov $0x59f470, %esi
mov $1024, %ecx
rep outsb

# Actual menu call site, on a cleared surface.
mov $0x476d2e, %eax
call *%eax
call report
# Additional calls exercise the same renderer's clipping and shadow branch.
.macro draw x,y
mov $0x200000, %edi
mov $153600, %ecx
mov $0x5a5a5a5a, %eax
rep stosl
push $\y
push $\x
push $0
push $0x59f470
push $0xade300
mov $0x494170, %eax
call *%eax
add $20, %esp
call report
.endm
draw -251,-15
draw 310,440
draw 5003,103
mov $1, %al
out %al, $0xf4
hlt
report:
mov $0xe9, %dx
mov $0x200000, %esi
mov $614400, %ecx
rep outsb
ret

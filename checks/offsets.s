.code32
cli
cld
mov $0x3ff000,%esp
mov $0x3ff400,%ebp
mov $0xa5a5a5a5,%eax
.macro dirty base, size
mov $\base,%edi
mov $(\size / 4),%ecx
rep stosl
.endm
dirty 0x9d5ef0,256
dirty 0x9e5000,5120
dirty 0x9e3c00,5120
dirty 0x9d93d0,10240
dirty 0x9de410,10240
dirty 0x9d6bd0,10240
dirty 0x9dbc00,10240
movl $1,0x4b5658
mov $0x40f743,%eax
call *%eax
mov $0xe9,%dx
.macro dump base, size
mov $\base,%esi
mov $\size,%ecx
rep outsb
.endm
dump 0x9d5ef0,256
dump 0x9e5000,5120
dump 0x9e3c00,5120
dump 0x9d93d0,10240
dump 0x9de410,10240
dump 0x9d6bd0,10240
dump 0x9dbc00,10240
dump 0xa133c0,4
mov $1,%al
out %al,$0xf4
hlt

.include "offset_files.inc"

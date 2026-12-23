.code32
cli
cld
mov $0x3ff000,%esp
mov $0x402390,%eax
call *%eax
mov $0x492b70,%eax
call *%eax
movw $-1,0x804310
movw $-1,0x83a402
movw $1,0x6e5b38
movw $-1,0x66d418
movw $0,0x4d85a0
movw $0,0x5474a8
movl $4,0x719fd0+3*4
movl $6,0x719fd0+33*4
movw $30,0x71693e
movw $20,0x80315c
movw $15,0x7166a4
movw $16,0x85e76a
movw $4,0x85e768
movl $0,0x4b565c
movl $55,0x4d97f0
movl $-3,0x4e0c08
movl $27,0x4e0c0c
movw $2,0x67fe10
movw $14,0x67fe12
movw $1,0x67fe1c
movl $2500<<16,0x67fe20
movw $2500,0x67fe24
movl $1600<<16,0x67fe28
movl $1216<<16,0x67fe2c
.macro create type,x,y,unit=-1
push $\unit
push $-1
push $\y
push $\x
push $2
push $\type
mov $0x429de0,%eax
call *%eax
add $24,%esp
.endm
create 4,1530,1220
movl $78,0x71b630
create 29,1600,1216
create 4,1599,1216,0
movl $900,0x71b6ac+2*0x410
create 11,1600,1216,1
movl $1,0x71b6ac+3*0x410
create 4,4010,4060
movl $901,0x71b6ac+4*0x410
jmp frames

.include "table_files.inc"
frames:
mov $0x3fe000,%ebp
movw $900,0x6df0f8
movl $0,0x181000
frame:
mov $0x492bd0,%eax
call *%eax
mov $0x45b430,%eax
call *%eax
movw $0,0x77b4d8
mov $0x42de70,%eax
call *%eax
mov 0x181000,%eax
and $7,%eax
cmp $3,%eax
je report
xor %esi,%esi
mov $0x4189e9,%eax
call *%eax
report:
mov $0xe9,%dx
.macro dump base, count
mov $\base,%esi
mov $\count,%ecx
rep outsb
.endm
dump 0x4d97f0,4
dump 0x804310,2
dump 0x6df3d4,2
dump 0x9d6304,4
dump 0x4e0c08,8
dump 0x4b565c,4
dump 0x9e3bc0,32
dump 0x77b4d8,2
dump 0x668920,16
dump 0x70e430,8
dump 0x7534d0,16
dump 0x754bf0,16
dump 0x6729c0,16
dump 0xa580c4,4+28*4
dump 0x71b600,0x410*8
dump 0x67fe10,0x6d0
# Hash each full grid and emit it directly after the last frame.
mov $0x668cf0,%esi
call hash
mov $0x70e620,%esi
call hash
movw $3,0x6df0f8
incl 0x181000
cmpl $165,0x181000
jb frame
dump 0x668cf0,16384
dump 0x70e620,16384
mov $1,%al
out %al,$0xf4
hlt

hash:
mov $2166136261,%eax
mov $4096,%ecx
1:
xor (%esi),%eax
imul $16777619,%eax
add $4,%esi
loop 1b
push %eax
mov %esp,%esi
mov $4,%ecx
rep outsb
pop %eax
ret

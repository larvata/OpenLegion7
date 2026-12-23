.code32
# Run the state CRC at 0x435fb0 on hashed memory with four object counts.
base:
cli
cld
mov $0x3ff000,%esp
.macro emit addr
movl \addr,%eax
call send
.endm
.irp id,0,1,2,3
# Every byte from 0x4afa58 to 0x9e2db0 is the top byte of a mixed hash
# of its address and the scenario, so a shifted field reads other bytes.
mov $0x4afa58,%edi
1:
imul $0x9e3779b1,%edi,%eax
add $(\id*0x1000193),%eax
mov %eax,%edx
shr $15,%edx
xor %edx,%eax
imul $0x85ebca6b,%eax,%eax
shr $24,%eax
mov %al,(%edi)
inc %edi
cmp $0x9e2db0,%edi
jb 1b
movl $(0x2a5+\id),0x90a27c
.if \id == 0
movw $5,0x6e5b38
movw $3,0x83a402
.elseif \id == 1
movw $-1,0x6e5b38
movw $-1,0x83a402
.elseif \id == 2
movw $0,0x6e5b38
movw $0,0x83a402
.else
movw $179,0x6e5b38
movw $99,0x83a402
.endif
mov $0x435fb0,%eax
call *%eax
call send
emit 0x4b6530
emit 0x4b6534
.endr
mov $1,%al
out %al,$0xf4
hlt
send:
push %eax
out %al,$0xe9
shr $8,%eax
out %al,$0xe9
shr $8,%eax
out %al,$0xe9
shr $8,%eax
out %al,$0xe9
pop %eax
ret

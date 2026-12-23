.code32
cli
cld
fninit
mov $0x3ff000,%esp
movl $5,0xaa2220
movl $6,0xaa2248
movl $5,0xa580b0
movl $31,0xac2940
movl $63,0xac2948
movl $31,0xaa27a8
movl $11,0xa820d8
movl $5,0xa820ec
movl $0,0xac2934
movl $1,0x4d7db4
cmpl $0,0x180038
jne menu
mov 0x180020,%eax
call *%eax
mov $0x4000000,%edi
mov $0x507498,%esi
mov $65536,%ecx
rep movsl
movl $0x3c00000,0x180040
mov $0x190000,%ecx
push $0x507498
pushl 0x180024
pushl 0x180028
push $0x180100
mov $0x406620,%eax
call *%eax
mov %eax,0x4c5f08
mov 0x190d1c,%ebp
inc %ebp
push %edi
mov $0x200000,%edi
mov $153600,%ecx
mov $0xa5a5a5a5,%eax
rep stosl
pop %edi
cmpl $0,0x180048
jne timed
1:
push $0x200000
pushl 0x18002c
pushl 0x180030
push $0
mov $0x4790e0,%eax
call *%eax
add $16,%esp
stosl
mov $0x190d20,%esi
mov $3,%ecx
rep movsl
mov $0x200000,%esi
mov $153600,%ecx
rep movsl
# Stop on early failure as the cinematic caller does. Exercise one
# extra call only when the declared final frame was reached normally.
test %eax,%eax
jnz 4f
cmp $2,%ebp
ja 5f
4:
dec %ebp
jnz 1b
5:
finish:
mov %edi,0x180034
mov $1,%al
out %al,$0xf4
hlt
.org 512
mov $0x180000,%eax
ret
.org 544
# HeapAlloc
mov 0x180040,%eax
mov 12(%esp),%edx
add $15,%edx
and $-16,%edx
add %edx,0x180040
ret $12
.org 608
# fread on an in-memory stream
push %esi
push %edi
mov 12(%esp),%edi
mov 16(%esp),%ecx
imul 20(%esp),%ecx
mov 24(%esp),%edx
mov (%edx),%esi
xor %eax,%eax
cmp 4(%edx),%ecx
ja 2f
mov 20(%esp),%eax
jmp 3f
2:
mov 4(%edx),%ecx
3:
sub %ecx,4(%edx)
rep movsb
mov %esi,(%edx)
pop %edi
pop %esi
ret

# Run the original menu initialization and four quadrant update sites.
menu:
movl $0x2000000,0x180040
movl $0x200000,0x4d7dc8
mov $0x4000000,%edi
mov 0x180038,%ebp
pushl 0x18003c
mov $0x49c530,%eax
call *%eax
add $4,%esp
mov $2,%esi
mov $0x47560d,%eax
call *%eax
call state
update:
mov $0x476b12,%eax
call *%eax
call state
mov $0x200000,%esi
mov $153600,%ecx
rep movsl
dec %ebp
jnz update
jmp finish

state:
mov 0x4d97f0,%eax
stosl
mov 0x4c4e7c,%eax
stosl
mov 0x4c4e80,%eax
stosl
mov $0x59f880,%esi
mov $4,%ecx
rep movsl
xor %edx,%edx
slot:
mov 0x4c5f08(,%edx,4),%esi
add $0xd20,%esi
mov $3,%ecx
rep movsl
inc %edx
cmp $4,%edx
jb slot
ret

.org 1024
# 0x478f80 adapter. Each slot has an independent stream and decoder.
push %ebx
mov 12(%esp),%ebx
mov 8(%esp),%eax
sub $0x4c4e90,%eax
xor %edx,%edx
mov $80,%ecx
div %ecx
mov %ebx,%ecx
shl $5,%ecx
add $0x182000,%ecx
mov %ecx,0x180044
mov 0x181000(,%eax,8),%edx
mov %edx,(%ecx)
mov %edx,8(%ecx)
mov 0x181004(,%eax,8),%edx
mov %edx,4(%ecx)
movl $0x41,12(%ecx)
mov %ebx,%ecx
shl $12,%ecx
add $0x190000,%ecx
push $0x507498
pushl 24(%esp)
pushl 24(%esp)
pushl 20(%esp)
mov $0x406620,%eax
call *%eax
mov %eax,0x4c5f08(,%ebx,4)
pop %ebx
ret
.org 1280
mov 0x180044,%eax
ret

# 0x40e6ea cinematic loop, with scripted ticks and input.
timed:
mov %edi,0x18004c
mov %esp,%ebp
sub $8,%esp
movl $0x200000,0x4d7dc8
mov $0x40e6ea,%eax
jmp *%eax
.org 1408
mov 0x180050,%eax
incl 0x180050
mov 0x1b0000(,%eax,4),%eax
ret
.org 1536
incl 0x180058
ret
.org 1600
# Replay displaced instructions at 0x40e799, then snapshot each step.
sub $100,%edi
inc %ebx
mov -8(%ebp),%eax
call snapshot
mov $0x40e7a0,%ecx
jmp *%ecx
.org 1664
# Report final clock and pump counters even on input cancellation.
mov 0x18004c,%edi
mov $0x180050,%esi
mov $3,%ecx
rep movsl
jmp finish
snapshot:
pushal
mov %edi,%edx
mov 0x18004c,%edi
stosl
mov %edx,%eax
stosl
mov %esi,%eax
stosl
mov $0x180050,%esi
mov $3,%ecx
rep movsl
mov $0x190d20,%esi
mov $3,%ecx
rep movsl
mov $0x200000,%esi
mov $153600,%ecx
rep movsl
mov %edi,0x18004c
popal
ret

.org 1856
# PeekMessageA. Supply one key message on the first of six polls.
xor %eax,%eax
incl 0x18005c
cmpl $6,0x18005c
jne 1f
movl $0,0x18005c
1:
cmpl $1,0x18005c
jne 2f
incl 0x180054
mov 0x180054,%ecx
cmp 0x180048,%ecx
jne 2f
mov 4(%esp),%ecx
movl $0,(%ecx)
movl $0x100,4(%ecx)
movl $27,8(%ecx)
movl $0x10001,12(%ecx)
inc %eax
2:
ret $20
.org 1984
# TranslateMessage
xor %eax,%eax
ret $4
.org 2016
# DispatchMessageA through the registered window procedure
mov 4(%esp),%eax
pushl 12(%eax)
pushl 8(%eax)
pushl 4(%eax)
pushl (%eax)
mov $0x495160,%eax
call *%eax
ret $4

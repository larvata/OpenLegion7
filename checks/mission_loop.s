.code32
base:
cli
cld
mov $0x3ff000,%esp
mov $0x3ff400,%ebp
movl $(0x100020+ticks-base),0xac4658
movl $(0x100020+peek-base),0xac45fc
movl $(0x100020+translate-base),0xac45b4
movl $(0x100020+dispatch-base),0xac45c4
movb $0xe9,0x416fe0
movl $(0x100020+step-base-0x416fe5),0x416fe1
movl $0x1234,0xac2930
.set scenario,0x190000
.set polls,0x190004
.set steps,0x190008
.set tick,0x19000c
# malloc at 0x49d370 serves 0x495ae0 the controlled 160 x 160 image.
movb $0xb8,0x49d370
movl $0x1e0000,0x49d371
movb $0xc3,0x49d375
movb $0xe9,0x41c860
movl $(0x100020+before-base-0x41c865),0x41c861
.set frames,0xa580c0
.macro emit addr
movl \addr,%eax
call send
.endm
.irp id,0,1,2,3,4,5,6,7
movl $\id,scenario
movl $0,polls
movl $0,steps
movl $1000,0x92ab24
movl $1048,tick
movl $0,0x90a284
movw $1,0x6e5a60
.if \id == 1
movl $1128,tick
.elseif \id == 2
movl $-30,0x92ab24
movl $18,tick
.elseif \id == 7
movw $2,0x6e5a60
.elseif \id >= 3
movl $1210,tick
.endif
# 0x41c860 inputs: options request, its blocker, players and pause.
movw $0,0x71b3e2
movw $0,0x716632
movw $1,0x803c40
movl $5,0x66d3a0
movl $77,0x4af818
.if \id == 1
movw $1,0x71b3e2
movw $1,0x716632
movw $2,0x803c40
.elseif \id == 2
movw $1,0x71b3e2
movw $2,0x803c40
.elseif \id == 5
movw $9,0x71b3e2
movw $3,0x803c40
movl $0,0x66d3a0
.elseif \id == 6
movw $-1,0x803c40
.endif
movl $7,frames
movl $2,0xa660c8
movl $9,0xa740d0
movl $11,0xa82100
movl $0,0x4d7de0
movl $0,0x4d7db4
movl $33,0x4b570c
# Installed FOGGY, SNOWFOG and INDFOG banks staged at 0x1b0000.
mov $(0x1b0000+(\id%3)*0x5000),%esi
mov $0x1d0000,%edi
mov $16740,%ecx
rep movsb
movl $0x1d0000,0x763370
pushl 0x763370
mov $0x495ae0,%eax
call *%eax
add $4,%esp
# Phases above 23 bits, fractional carries and unequal views.
movl $(\id*0x1ff000),0xa57564
movl $(\id*0x3f0000),0xa57568
movl $(\id*0x3fe000),0xa57558
movl $(\id*0x210000),0xa5755c
movl $8,frames+4
movl $10,0xa660cc
movl $12,0xa740d4
mov $0x492b70,%eax
call *%eax
movw $(0xffff-\id),0x507474
mov $0x4f7358,%edi
mov $65536,%ecx
mov $0x55,%al
rep stosb
mov $0x4b8020,%edi
mov $256,%ecx
mov $0x41,%al
rep stosb
.if \id != 1
movb $0,0x4b8020+\id
.endif
mov $0x41d0a7,%eax
call *%eax
sete %al
out %al,$0xe9
emit 0x92ab24
emit 0x90a284
movzwl 0x6e5a60,%eax
call send
call headers
emit 0x4d7de0
emit 0x4b570c
movzwl 0x507474,%eax
call send
emit 0x66d3a0
emit 0x4af818
movzwl 0x71b3e2,%eax
call send
mov $(0x4f7358+1024*(63-\id)),%esi
mov $1024,%ecx
mov $0xe9,%dx
rep outsb
mov $(0x4f7358+1024*((64-\id)&63)),%esi
mov $1024,%ecx
rep outsb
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
headers:
emit 0x4d7dd4
emit 0x4d7ddc
emit frames
emit frames+4
emit 0x4d7dd8
emit 0xa660c8
emit 0xa660cc
emit 0xa740d0
emit 0xa740d4
emit 0xa82100
ret
ticks:
incl tick
emit tick
ret
before:
push %esi
call headers
emit 0xa57564
emit 0xa57568
emit 0xa57558
emit 0xa5755c
mov $0x1d0000,%esi
mov $16740,%ecx
mov $0xe9,%dx
rep outsb
pop %esi
emit 0x4b570c
# Run the original from 0x41c866 after its displaced prologue.
push %ebp
mov %esp,%ebp
sub $0x58,%esp
push $0x41c866
ret
step:
emit 4(%esp)
emit 0x92ab24
call headers
mov 0x4d7dd4,%eax
movl $17,4(%eax)
movl $18,0xa82100
incl steps
cmpl $3,scenario
jne 1f
movw $0,0x6e5a60
1:
cmpl $6,scenario
jne 2f
movl $333,0x92ab24
movw $2,0x6e5a60
2:
ret
peek:
.irp offset,4,8,12,16,20
emit \offset(%esp)
.endr
incl polls
mov polls,%eax
and $1,%eax
ret $20
translate:
mov $0x54,%eax
call send
emit 4(%esp)
ret $4
dispatch:
mov $0x44,%eax
call send
emit 4(%esp)
cmpl $4,scenario
jne 1f
movw $0,0x6e5a60
1:
cmpl $5,scenario
jne 2f
cmpl $3,polls
jne 2f
movw $0,0x6e5a60
2:
ret $4

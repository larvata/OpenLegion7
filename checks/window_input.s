.code32
base:
cli
cld
fninit
mov $0x3ff000,%esp
.macro hook addr, target
movl $(0x100020+\target-base),\addr
.endm
.macro dump addr, size
mov $\addr,%esi
mov $\size,%ecx
call trace_bytes
.endm
# Give the game a successful RGB565 DirectDraw device. Keep the same
# allocation addresses across restores. The PE releases and recreates
# its own descriptor and both tables at 0x4940d0 and 0x493d20.
.set device,0x190100
.set primary,0x190104
.set back,0x190108
.set vtable,0x190200
.set desc,0x1e0000
.set iconic,0x190000
.set sleeps,0x190004
.set elapsed,0x190008
movl $vtable,device
movl $vtable,primary
movl $vtable,back
hook vtable+8,return4
hook vtable+0x18,surface
hook vtable+0x30,screen
hook vtable+0x50,return12
hook vtable+0x54,return16
hook vtable+0x80,return8
hook 0xac43e8,create
hook 0xac45d0,return4
hook 0xac45d4,return4
hook 0xac45d8,return4
hook 0xac45e0,is_iconic
hook 0xac45e8,return16
hook 0xac45a8,return8
hook 0xac4490,delay
movb $0xe9,0x49c970
movl $(0x100020+alloc-base-0x49c975),0x49c971
movb $0xc3,0x49cad0
movl $0x1f0000,0x4d85a8
movl $1,0x4d85ac
movl $1,0x4aea54
pushl 0x4d85a8
mov $0x493d20,%eax
call *%eax
add $4,%esp
movl $back,0x4d7dc0
mov $0x180004,%ebx
dump 0x180000,4

next:
mov %ebx,%esi
mov $24,%ecx
call trace_bytes
movl $0,sleeps
movl $0,elapsed
testb $1,8(%ebx)
jz 1f
movl $2,0xa580c0
movl $1,0xa660c8
movl $0,0xa740d0
movl $5,0xa580c4
movl $7,0xa660cc
movl $9,0xa740d4
movl $416,desc+8
movl $123,desc+0x3a6c
movl 8(%ebx),%eax
shr $1,%eax
and $1,%eax
mov %ax,0x9e2570
movl 8(%ebx),%eax
shr $2,%eax
and $1,%eax
mov %eax,0x6e5a60
movl 8(%ebx),%eax
shr $3,%eax
and $1,%eax
mov %ax,0x5474a8
1:
xorl %eax,%eax
cmpw $9,(%ebx)
sete %al
mov %eax,iconic
cmpw $7,(%ebx)
jne 2f
push $0
push $0
push $0x1c
push $1
mov $0x4052c0,%eax
call *%eax
2:
pushl 20(%ebx)
pushl 16(%ebx)
pushl 12(%ebx)
push $1
mov $0x4052c0,%eax
call *%eax
.irp addr,0x4aea3c,0x4aea40,0x4aea44,0x4aea48,0x9e2570
dump \addr,2
.endr
dump 0x71b3e0,512
dump 0x507364,4
dump 0x4aea50,8
dump sleeps,8
dump 0xa580c0,8
dump 0xa660c8,8
dump 0xa740d0,8
.irp addr,0x4d7db4,0x4d7db8,0x4d7dc0,0x4d8a24
xor %eax,%eax
cmpl $0,\addr
setne %al
call trace_al
.endr
cmpl $0,0x4d8a24
je 3f
dump desc+8,4
dump desc+0x3a6c,4
3:
add $24,%ebx
decl 0x180000
jnz next
jmp trace_finish

alloc:
mov $desc,%eax
cmpl $0x3a78,4(%esp)
je 1f
mov $0x1a0000,%eax
cmpl $0x40000,4(%esp)
je 1f
mov $0x198000,%eax
cmpl $0x2000,4(%esp)
jne trace_full
1: ret
delay:
incl sleeps
mov 4(%esp),%eax
add %eax,elapsed
ret $4
is_iconic:
mov iconic,%eax
ret $4
create:
mov 8(%esp),%eax
movl $device,(%eax)
jmp return12
surface:
mov 12(%esp),%eax
movl $primary,(%eax)
cmp $0x4d7db8,%eax
je return16
movl $back,(%eax)
jmp return16
screen:
mov 8(%esp),%eax
movl $0xf800,0x58(%eax)
movl $0x7e0,0x5c(%eax)
movl $0x1f,0x60(%eax)
jmp return8
return4:
xor %eax,%eax
ret $4
return8:
xor %eax,%eax
ret $8
return12:
xor %eax,%eax
ret $12
return16:
xor %eax,%eax
ret $16
.include "trace_buffer.inc"

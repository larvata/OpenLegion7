.ifndef display_first
.set display_first,0x200000
.set display_second,0x2000000
.endif
.macro setup_display
movl $0,0x4c4e70
movl $0x106020,0xac45bc
movl $0x190200,0x190100
movl $0x190200,0x190104
movl $0x106120,0x190264
movl $0x106220,0x190280
movl $0x190100,0x4d7db8
movl $0x190104,0x4d7dbc
movl $640,0x190004
movl $480,0x190008
movl $11,0x190010
movl $5,0x190014
movl $5,0x19001c
movl $6,0x190020
movl $0,0x190028
movl $5,0x19002c
movl $-5,0x4b95fc
movl $7,0x4b9600
.endm

.org 0x6000
# GetCursorPos. Script both positive and wrapping coordinates.
mov 4(%esp),%ecx
mov 0x190300,%eax
mov %eax,(%ecx)
neg %eax
mov %eax,4(%ecx)
incl 0x190300
mov $1,%eax
ret $4

.org 0x6100
# DirectDraw Lock. Alternate the back buffer to test 0x496140 rebinding.
mov 12(%esp),%edx
cmpl $108,(%edx)
jne display_failed
cmpl $1,16(%esp)
jne display_failed
mov $0x300000,%eax
cmpl $0x190100,4(%esp)
je locked
mov $display_first,%eax
testl $1,0x190304
jz locked
mov $display_second,%eax
locked:
mov %eax,36(%edx)
xor %eax,%eax
ret $20

.org 0x6200
# DirectDraw Unlock. Only the primary unlock publishes a frame.
cmpl $0x190100,4(%esp)
jne unlocked
incl 0x190304
push %esi
mov $0xe9,%dx
capture_primary
pop %esi
unlocked:
xor %eax,%eax
ret $8
display_failed:
mov $3,%al
out %al,$0xf4
hlt

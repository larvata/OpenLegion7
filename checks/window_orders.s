.set WINDOW_ORDERS,1
.include "orders_loop.s"

default_proc:
xor %eax,%eax
ret $16

# ESI points at the next desired sample. Generate messages only for
# button and key edges. The game itself can consume a key between frames.
window_orders:
pushl (%esi)
push $0
push $0x84
push $1
mov $0x4052c0,%eax
call *%eax
.irp offset,4,6
movzwl \offset(%esi),%eax
.if \offset == 4
cmpw 0x4aea44,%ax
mov $0x202,%ecx
.else
cmpw 0x4aea48,%ax
mov $0x205,%ecx
.endif
je 1f
sub %eax,%ecx
pushl (%esi)
push $0
push %ecx
push $1
mov $0x4052c0,%eax
call *%eax
1:
.endr
mov $1,%edi
2:
xor %eax,%eax
cmpw %di,8(%esi)
je 3f
cmpw %di,10(%esi)
jne 4f
3:
inc %eax
4:
cmpw 0x71b3e0(,%edi,2),%ax
je 5f
mov %edi,%edx
and $127,%edx
shl $16,%edx
test $128,%edi
jz 6f
or $0x1000000,%edx
6:
inc %edx
mov $0x101,%ecx
sub %eax,%ecx
test %eax,%eax
jnz 8f
or $0xc0000000,%edx
8:
push %edx
push $0
push %ecx
push $1
mov $0x4052c0,%eax
call *%eax
5:
inc %edi
cmp $256,%edi
jne 2b
ret

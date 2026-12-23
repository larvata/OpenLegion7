.set JIVE_PLACEMENT,1
.include "jive_orders.s"

# 0x404a1e precedes the six cell tests for each PAStart candidate.
# Stop when one unit has returned twice to its first location.
placement_attempt:
pushal
mov %ebx,0x1f6000
mov %esi,0x1f6004
mov %ebp,0x1f6008
movzwl %di,%eax
mov %eax,0x1f600c
movzwl 0x36(%esp),%eax
mov %eax,0x1f6010
mov 0x48(%esp),%eax
mov %eax,0x1f6014
mov 0x104(%esp),%eax
mov %eax,0x1f6018
mov %ebx,%edx
shl $7,%edx
add %esi,%edx
mov $0x1f601c,%edi
.irp addr,0x835a7e,0x6d40ae,0x835afe,0x835a7f,0x8359fe,0x835a7d
mov \addr(%edx),%al
stosb
.endr
region 0x1f6000,34
mov 0x1f600c,%eax
cmp 0x1f6034,%eax
je 1f
mov %eax,0x1f6034
movl $0,0x1f6030
1:
incl 0x1f6030
cmpl $129,0x1f6030
je trace_finish
popal
mov %ebx,%edx
shl $7,%edx
push $0x404a23
ret

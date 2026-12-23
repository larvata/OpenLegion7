# Paired with check_allocations in live_clock.hpp. Preserve the
# caller's registers even when this is reached via DirectDraw Unlock.
allocation_trace:
pushal
region 0x4aebe0,2
region 0xa06fd0,2
region 0xa06fa0,4
region 0xa06f9c,4
region 0xa10c24,4
region 0xa10c28,4
region 0x190308,4
region 0x1903a0,4
region 0x4aebdc,2
movzwl 0x4aebdc,%ecx
shl $1,%ecx
mov $0xa10cb0,%esi
call trace_bytes
movzwl 0x4aebdc,%ecx
shl $2,%ecx
mov $0xa06fe0,%esi
call trace_bytes
movzwl 0x4aebdc,%ecx
shl $2,%ecx
mov $0xa0be00,%esi
call trace_bytes
popal
ret

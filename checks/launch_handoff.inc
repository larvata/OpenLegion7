.irp addr,0x4d97f0,0x4b95f8,0x8564ec,0x7533c8
region \addr,4
.endr
.irp addr,0x5474b4,0x8574f8,0x835034,0x4b95e8,0x4aea3c,0x4aea40,0x4aea44,0x4aea48
region \addr,2
.endr
region 0x9d5af0,1024
.ifdef JIVE_LOOP
region 0x4b9608,4
region 0x85ef60,1024*80
.endif
.ifndef BOOT_LOOP
mov trace_cursor,%ebp
.endif
# Compare the startup allocations again after real SDL menu selection.
# Keep this data separate from the state passed to the mission guest.
.include "network_tables.inc"
mov $0x3c20000,%esi
mov 0x181000,%ecx
sub %esi,%ecx
call trace_bytes
region 0x70db34,2
# The 0x45128c call overwrites the initial team count before the menu.
.irp addr,0x4e7350,0x803c40,0x507358,0x834f88
region \addr,2
.endr

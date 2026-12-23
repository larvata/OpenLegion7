.set LAUNCH_LOOP,1
.include "live_loop.s"
.ifdef SWITCH_SLOT
.set full_world,1
.endif
.ifdef BOOT_LOOP
.set full_world,1
.endif
.ifdef full_world
.include "allocation_trace.inc"
.endif

# Continue with the menu's own data in a fresh guest at 0x4515e9.
# The regular live loop compares all the InitGame unlocks. Here we
# follow the mission through its natural loss and the following retry.
launch_enter:
.ifdef SWITCH_SLOT
call install_options
.endif
movl $1,0x19033c
mov $0x190404,%esi
.irp addr,0x4b95f8,0x8564ec,0x7533c8
lodsl
mov %eax,\addr
.endr
.irp addr,0x5474b4,0x8574f8,0x835034,0x4b95e8,0x4aea3c,0x4aea40,0x4aea44,0x4aea48
lodsw
mov %ax,\addr
.endr
mov $0x9d5af0,%edi
mov $256,%ecx
rep movsl
ret

launch_frame:
.ifdef SWITCH_SLOT
cmpl $1,0x190354
jne 4f
cmpl $21,0x19032c
jne 4f
call allocation_trace
4:
.endif
.ifdef JIVE_LOOP
region 0x4b9608,4
.endif
.irp addr,0x190354,0x19032c,0x6df3b0,0x8351d0,0x4d97f0,0x90a27c,0x9d49c0,0x4b6530,0x4b6534,0x9e2d84,0x4b56f8
region \addr,4
.endr
.irp addr,0x6e5a60,0x8574f8,0x4b95e4,0x4b95e8,0x7168ce,0x71693e,0x6e5b38,0x83a402,0x804310
region \addr,2
.endr
mov 0x19032c,%eax
cmp $120,%eax
jbe 1f
test $15,%eax
jz 1f
cmpw $1,0x6e5a60
je 2f
1:
region 0x9d5af0,1024
region 0x5bbd40,7*32
region 0x67fe10,180*1744
.ifdef full_world
region 0x805df0,800*224
region 0x71b600,220*1040
.endif
region 0x300000,614400
2:
.ifdef BOOT_AUDIO
call compare_sound
.endif
.ifdef RESUME_LOOP
cmpl $20,0x19032c
jne 4f
call enter_options
4:
cmpl $120,0x19032c
jae save_result
.endif
.ifdef BOOT_LOOP
cmpl $120,0x19032c
jae trace_finish
.endif
cmpl $1,0x190354
jne 3f
.ifdef SWITCH_SLOT
call switch_input
.endif
cmpl $4800,0x19032c
jae failed
# Let the original execute its exit, menu decision, frees and reload.
jmp continue_loop
3:
cmpl $2,0x190354
jne failed
cmpl $120,0x19032c
jb continue_loop
.ifdef SWITCH_SLOT
region 0x1d0000,8
region 0x1d0040,10
region 0x5474b4,2
region 0x6cdf10,2
region 0x835034,2
.endif
jmp trace_finish

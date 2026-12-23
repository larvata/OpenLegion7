.code32
loading_base:
cli
cld
fninit
jmp start
.set FILE_TABLE,0x1a0000
.include "graphic_files.inc"
.include "fog_heap.inc"
.macro region base, size
mov $\base,%esi
mov $\size,%ecx
call trace_bytes
.endm
# Both locks return the same back buffer, primary is independent.
.macro capture_primary
.ifdef RESUME_LOOP
cmpl $1,0x4af818
jne 8f
cmpl $20,0x19032c
jne 8f
push %ecx
region 0x300000,614400
incl 0x1d22f8
pop %ecx
8:
.endif
# From the loading clear through the last InitGame flip. After the
# scheduler starts, capture the primary at the end of each iteration.
cmpl $0,0x19033c
jne 9f
push %ecx
region 0x190324,4
region 0x190328,4
region 0x300000,614400
pop %ecx
9:
.endm
.set display_first,0x200000
.set display_second,0x200000
.include "loading_display.inc"
.include "startup_input.inc"
# GlobalAlloc for 0x407fb4. Keep addresses stable until the final
# GlobalFree. Each call to 0x407fa0 clears its own allocation.
.org 0x6400
.include "global_graphics.inc"
.org 0x6500
# Sleep
.ifdef TRANSITION_AUDIO
cmpl $1,0x190358
jne 1f
pushal
mov 36(%esp),%eax
call advance_audio
popal
1:
.endif
movl 4(%esp),%eax
add %eax,0x190324
ret $4
.org 0x6540
# GetTickCount
mov 0x19030c,%eax
ret
ticks:
.ifdef NEXT_LOOP
cmpl $0x40e6f2,(%esp)
je movie_time
cmpl $0x40e701,(%esp)
je movie_time
cmpl $0x40e746,(%esp)
jne 1f
movie_time:
.ifdef TRANSITION_AUDIO
cmpl $0,0x190350
je 2f
pushal
mov $100,%eax
call advance_audio
popal
2:
.endif
addl $100,0x190350
cmpl $600,0x190350
jb 3f
movw $1,0x71b3e2
3: mov 0x190350,%eax
ret
1:
.endif
cmpl $0x40ea7a,(%esp)
je 2f
cmpl $0x40f13e,(%esp)
je 2f
cmpl $0x41d0cd,(%esp)
jne 1f
2: addl $50,0x190324
1:
mov 0x190324,%eax
ret
cursor:
mov 4(%esp),%eax
.ifdef ORDERS_LOOP
push %edx
movswl 0x4aea3c,%edx
mov %edx,(%eax)
movswl 0x4aea40,%edx
mov %edx,4(%eax)
pop %edx
.else
movl $320,(%eax)
movl $240,4(%eax)
.endif
mov $1,%eax
ret $4
peek:
incl 0x190328
xor %eax,%eax
ret $20
integers:
.ifdef JIVE_ORDERS
mov 16(%esp),%eax
call jive_check
.endif
cmpl $0x4ae49c,8(%esp)
jne 1f
mov 0x175000,%eax
movzwl 0x175200(,%eax,2),%eax
ret $16
1:
cmpl $0x4ae490,8(%esp)
je 2f
cmpl $0x4ae488,8(%esp)
je 2f
cmpl $0x4ae480,8(%esp)
jne setup_integer
2:
mov 12(%esp),%eax
ret $16
text:
.ifdef JIVE_ORDERS
mov 24(%esp),%eax
call jive_check
.endif
cmpl $0x4ae47c,12(%esp)
jne strings
push %esi
push %edi
mov $0x4ae474,%eax
sub 16(%esp),%eax
cmp $56,%eax
ja failed
shr $3,%eax
imul $60,%eax,%esi
add $0x17a000,%esi
mov 24(%esp),%edi
xor %ecx,%ecx
1:
lodsb
stosb
inc %ecx
test %al,%al
jne 1b
lea -1(%ecx),%eax
pop %edi
pop %esi
ret $24
.org 0x6800
crt_time:
.ifdef PROFILE_LOOP
mov 0x190368,%eax
.else
mov $0x347a1dca,%eax
.endif
mov 4(%esp),%ecx
test %ecx,%ecx
je 1f
mov %eax,(%ecx)
1:
ret
heap:
cmpl $0x3a78,12(%esp)
jne 1f
mov $0x3c00000,%eax
ret $12
1: cmpl $0x2000,12(%esp)
jne 2f
mov $0x1c0000,%eax
ret $12
2: cmpl $0x40000,12(%esp)
jne 3f
mov $0x2200000,%eax
ret $12
3: cmpl $25600,12(%esp)
jne 4f
mov $0x1004e0,%eax
jmp *%eax
4: mov 0x190334,%eax
mov 12(%esp),%edx
add $15,%edx
and $-16,%edx
add %edx,0x190334
cmpl $0x6000000,0x190334
ja failed
ret $12
free_heap:
cmpl $0x3a00000,12(%esp)
jne 1f
mov $0x100520,%eax
jmp *%eax
1: mov $1,%eax
ret $12
.ifdef ORDERS_LOOP
.include "capture_stream.inc"
open_picture:
mov $0x190380,%eax
capture_stream 0x3800000
ret
.endif
open_files:
.ifdef RESUME_LOOP
cmpl $0x43221f,(%esp)
je save_raw
cmpl $0x433997,(%esp)
je save_slot
cmpl $0x4339dd,(%esp)
je read_raw
.endif
.ifdef TRANSITION_AUDIO
cmpl $0x46f8d8,(%esp)
je sound_file
.endif
.ifdef PLAY_AUDIO
mov 4(%esp),%eax
mov (%eax),%ecx
or $0x202020,%ecx
cmpl $0x5c786673,%ecx
je sound_file
.endif
.ifdef ORDERS_LOOP
cmpl $0x49aa08,(%esp)
je open_picture
.endif
.ifdef RELOAD_SLOT
cmpl $0x433aeb,(%esp)
je load_read
cmpl $0x433b1a,(%esp)
je load_temporary
cmpl $0x433b7c,(%esp)
je load_reopen
.endif
mov 4(%esp),%eax
cmpl $0x6d696e61,(%eax)
je 1f
mov $0x100320,%eax
jmp *%eax
1: push %eax
call open_table
add $4,%esp
test %eax,%eax
jz failed
push %esi
push %edi
mov %eax,%esi
.ifdef MENU_STREAMS
# The menu can keep several movies open at the same time.
mov 0x1d0024,%edi
addl $32,0x1d0024
cmp $0x4000,%edi
jae failed
add $0x1c8000,%edi
.else
mov $0x181400,%edi
.endif
mov %edi,%eax
mov $8,%ecx
rep movsl
pop %edi
pop %esi
ret
start:
.ifdef JIVE_PLACEMENT
movb $0xe9,0x404a1e
movl $(0x100020+placement_attempt-loading_base-0x404a23),0x404a1f
movl $-1,0x1f6034
.endif
movl $(0x100020+setup_directory-loading_base),0xac4518
movl $(0x100020+integers-loading_base),0xac4484
movl $(0x100020+text-loading_base),0xac4520
movl $0x106560,0xac451c
movl $0x106520,0xac4490
movl $0x106420,0xac44b0
movl $(0x100020+ticks-loading_base),0xac4658
movl $(0x100020+peek-loading_base),0xac45fc
mov $0x3ff000,%esp
.ifdef BOOT_LOOP
jmp boot_begin
.endif
.ifdef SCRIPTED_END
.ifdef NEXT_LOOP
region 0x175004,4
.endif
.endif
.ifdef ORDERS_LOOP
# Suppress external file output at editor exit. check-map-editor runs
# 0x408440 with memory-backed writes through the CRT boundary.
movb $0xc3,0x408440
.ifdef WINDOW_ORDERS
movl $(0x100020+default_proc-loading_base),0xac45e8
region 0x190e00,256
.endif
region 0x175004,4
region 0x190338,4
mov $0x191000,%esi
imul $12,0x190338,%ecx
call trace_bytes
.endif
.ifdef PROFILE_LOOP
call read_startup_profile
.endif
# The alternate menu already ran 0x450cb0 twice. Resume with all
# 1024 rows from that exit, including bytes beyond the terminators.
.ifndef JIVE_LOOP
mov $0x450cb0,%eax
call *%eax
.endif
.ifdef JIVE_ORDERS
# Direct starts use the same two text loads as MissionRuntime, before
# any menu controls modify their labels at 0x4758b0.
movl $1,0x4b9608
mov $0x450cb0,%eax
call *%eax
.endif
setup_display
movl $(0x100020+cursor-loading_base),0xac45bc
movl $0,0x4b95fc
movl $0,0x4b9600
movl $(0x100020+heap-loading_base),0xac454c
movl $0x4000000,0x190334
movl $(0x100020+free_heap-loading_base),0xac4548
movl $(0x100020+free_global-loading_base),0xac44b4
movl $(0x100020+open_files-loading_base-0x49c415),0x49c411
push $0x1f
push $0x7e0
push $0xf800
push $0x3d00000
mov $0x495d70,%eax
call *%eax
add $16,%esp
cmpl $0x3c00000,0x4d8a24
jne failed
movl $1,0x4d7db4
movl $0,0x4b5658
.ifndef PROFILE_LOOP
movw $0,0x4d85a0
.endif
movw $-1,0x835034
movw 0x175006,%ax
movw %ax,0x8574f8
.ifdef RELOAD_SLOT
movl $(0x100020+load_delete-loading_base),0xac4550
.ifndef SWITCH_SLOT
movw $7,0x835034
movw $1,0x8574f8
.endif
.endif
movw $1,0x803c40
.ifndef PROFILE_LOOP
movw $1,0x4e7350
movw $7,0x507484
movw $1,0x507490
movw $1,0x507480
movw $1,0x507478
movw $3,0x5474a0
movw $64,0x507368
movw $64,0x54749c
movw $68,0x5474b0
movl $1,0x50748c
movl $0,0x5474a4
.endif
movw 0x175004,%ax
movw %ax,0x5474b4
movw $1,0x4aee00
# Startup sets four at 0x450fb4, then resets the single-player
# teams and local player count at 0x45128c before the menu.
mov $0x40b8d0,%eax
call *%eax
movw $8,0x5474ac
movw $0x141,0x4b95e8
movw $1,0x90a280
movl $1,0x4b564c
movl $0x2400000,0x190308
.ifdef PROFILE_LOOP
.ifdef PROFILE_ORDERS
region 0x4b9608,4
.endif
region 0x85ef60,1024*80
.else
.ifdef JIVE_ORDERS
region 0x190364,8
region 0x85ef60,1024*80
mov 0x190364,%eax
mov %eax,0x19030c
.else
movl $0x12345678,0x19030c
.endif
.endif
movl $0x190104,0x4d7dc0
movl $0x200000,0x4d7db0
movl $0x200000,0x4d7dc8
movl $0x200000,0x3c00000
movw $320,0x4aea3c
movw $240,0x4aea40

.ifndef PROFILE_LOOP
movl $0x6c4c754e,0x507370
.endif
movl $0x6c4c754e,0x9e6e80
.ifdef PLAY_AUDIO
call init_sound
.ifdef TRANSITION_AUDIO
movl $(0x100020+set_timer-loading_base),0xac4654
.endif
.endif
.ifndef PROFILE_LOOP
.ifdef LAUNCH_LOOP
call launch_enter
pushl 0x190400
.else
push $42
.endif
mov $0x49c530,%eax
call *%eax
add $4,%esp
.endif
mov $0x478d30,%eax
call *%eax
observe_mission:
# Observe InitGame return and each submission. Resume the overwritten
# instructions and leave the simulation, display and poll loop intact.
# Read the actual key comparison operand before the later census
# overwrites it. The displaced load fully replaces EAX.
.ifdef ORDERS_LOOP
# Read the saved register after UpDateVisible, before the panel and
# the empty Shift-drag fallback at 0x460f10 reuse this stack slot.
movb $0xe9,0x418b24
movl $(0x100020+after_visible-loading_base-0x418b29),0x418b25
.endif
movb $0xe9,0x417cfe
movl $(0x100020+key_operand-loading_base-0x417d03),0x417cff
movb $0xe9,0x41d209
movl $(0x100020+snapshot-loading_base-0x41d20e),0x41d20a
movb $0xe9,0x451650
movl $(0x100020+after_load-loading_base-0x451655),0x451651
.ifdef SCRIPTED_END
movl $1,0x19033c
.endif
.ifdef LIVE_SAVE
movl $1,0x19033c
.endif
.ifdef BOOT_LOOP
popal
mov $1,%esi
push $0x4515ee
ret
.else
mov $0x4515e9,%eax
jmp *%eax
.endif
.ifdef ORDERS_LOOP
after_visible:
push %eax
mov -0x48(%esp),%eax
mov %eax,0x190348
pop %eax
movl $14,0x4d858c
push $0x418b2e
ret
.endif
key_operand:
mov -4(%ebp),%eax
mov %eax,0x190344
movswl 0x67fdbc,%eax
push $0x417d05
ret
after_load:
mov %esp,0x190340
mov $0x1ef000,%esp
pushal
movl $1,0x19033c
.ifdef LAUNCH_LOOP
.ifdef BOOT_LOOP
call allocation_trace
.endif
incl 0x190354
movl $0,0x19032c
jmp skip_initial
.endif
.ifdef SCRIPTED_END
cmpl $0,0x19034c
je skip_initial
.endif
.ifndef LIVE_SAVE
.irp addr,0x190304,0x190324,0x190328,0xa10c28,0x8564ec,0x7533c8
region \addr,4
.endr
.irp addr,0x6cdf10,0x70db34,0x7168ce,0x71693e,0x80315c,0x7166a4,0x83a402,0x6e5b38,0x804310
region \addr,2
.endr
.ifdef JIVE_ORDERS
region 0x4b9608,4
region 0x8046ec,2
region 0x507484,2
region 0x835250,4
region 0x6ccad8,4
.endif
.ifdef PROFILE_LOOP
.irp addr,0x507478,0x80315e,0x71b5f8,0x5474a0,0x5474b0,0x50748c
region \addr,2
.endr
.endif
.irp addr,0x4d97f0,0x90a27c,0x9d49c0,0x834f84,0x4afbe0,0x6cc850
region \addr,4
.endr
region 0x9d5af0,1024
region 0x5bbd40,7*32
region 0x5bdbf0,32*100
region 0x67fe10,180*1744
region 0x805df0,800*224
region 0x300000,614400
# Keep the actual address of each allocation, including empty slots.
region 0x4aebdc,2
movzwl 0x4aebdc,%ecx
shl $2,%ecx
mov $0xa06fe0,%esi
call trace_bytes
region 0x507474,2
region 0x507488,2
region 0x4e7358,1024
region 0x4f7358,16384
mov 0x190338,%eax
call trace_dword
.endif
skip_initial:
popal
mov 0x190340,%esp
mov %edi,0x4b564c
push $0x451656
ret
.ifdef RESTART_LOOP
next_mission:
.ifdef TRANSITION_AUDIO
pushal
region 0x54777c,640
popal
movl $0,0x190358
.endif
pushal
.irp addr,0x8574f8,0x6cdf10,0x4b95e8,0x4b95e4,0x835034
region \addr,2
.endr
region 0x4adb34,4
region 0x4afa58,128
region 0x190350,4
popal
cmp %si,0x4d85a0
push $0x451602
ret
.endif

snapshot:
# Do not overwrite the next call's EBP-4 with PUSHAD's EBX.
mov %esp,0x190340
mov $0x1ef000,%esp
pushal
incl 0x19032c
.ifdef LAUNCH_LOOP
jmp launch_frame
.endif
.ifdef RESTART_LOOP
.ifdef VICTORY_LOOP
# Observe the trigger, delay and mission number on both maps.
region 0x9e2d84,4
region 0x4b56f8,4
region 0x8574f8,2
jmp submitted_frame
.else
# After 20 genuine submissions apply the restart decision made by
# 0x43f7f0. The game frees its own banks and returns to 0x45165b.
cmpl $0,0x19034c
jne submitted_frame
.ifdef NEXT_LOOP
cmpl $19,0x19032c
jne 2f
movl $1,0x9e2d84
movl $480,0x4b56f8
jmp continue_loop
2:
.endif
cmpl $20,0x19032c
jne continue_loop
.endif
change_mission:
.ifdef TRANSITION_AUDIO
region 0x54777c,640
movl $1,0x190358
.endif
# Retired addresses can remain in unused command fields after 0x492b70.
region 0x4aebdc,2
movzwl 0x4aebdc,%ecx
shl $2,%ecx
mov $0xa06fe0,%esi
call trace_bytes
movb $0xe9,0x4515fb
movl $(0x100020+next_mission-loading_base-0x451600),0x4515fc
movl $1,0x19034c
movl $0,0x19032c
movl $0,0x19033c
.ifdef NEXT_LOOP
# 0x41c71a has advanced the campaign number on a victory. Point the
# profile adapters at the new briefing and leave the movie to the PE.
mov 0x175006,%ax
inc %ax
cmp %ax,0x8574f8
jne failed
cmpw $0,0x6e5a60
jne failed
incl 0x175000
mov $0x17a200,%esi
mov $0x17a000,%edi
mov $120,%ecx
rep movsl
movb $'C',0x507360
.else
movw $123,0x4b95e8
movw $0,0x4b95e4
movw $0,0x6e5a60
.endif
.ifdef VICTORY_LOOP
# The last input from the first map remains in effect during the transition.
movl $120,0x190338
mov $0x19b000,%esi
mov $0x191000,%edi
mov $360,%ecx
rep movsl
region 0x191000,120*12
jmp resume_loop
.else
jmp continue_loop
.endif
submitted_frame:
.endif
.ifdef LIVE_SAVE
cmpl $120,0x19032c
jb 2f
ja 1f
call save_test
jmp 2f
1:
call state_spans
.irp addr,0x4d97f0,0x9d49c0,0x4b6530,0x4b6534
region \addr,4
.endr
mov 0x4d7dd4,%esi
add $4,%esi
mov (%esi),%ecx
imul $28,%ecx,%ecx
add $4,%ecx
call trace_bytes
region 0x300000,614400
.else
.irp addr,0x19032c,0x6df3b0,0x8351d0,0x4d97f0,0x90a27c,0x9d49c0,0x4d7dd4,0x4d7dd8,0x4d7ddc,0x4b6530,0x4b6534,0x92ab24,0x753414,0x4d8a30,0x4d8a34,0x4d8a38,0x4d7de0,0xa82100,0x4c4e70,0x4c4e74,0x4d8a28,0x4d8a2c,0x549684,0x550988,0x54c680,0x55098c,0x550990,0x4c1dd4,0x4c1dd8,0x190328,0x190344
region \addr,4
.endr
.irp addr,0x6e5a60,0x7168ce,0x71693e,0x834f90,0x716674,0x66cd84,0x77b762,0x6e5b38,0x83a402,0x804310,0x67fd94,0x83a3f6,0x507474,0x507488,0x6dd174,0x6682d6,0x4c1db0,0x4e1088,0x4e1224,0x4e0d40,0x4e1650,0x4e15e4,0x4e1228,0x4e10dc,0x4e0f58,0x4e0d3c,0x4e1654,0x6dd230,0x67fdbc
region \addr,2
.endr
mov 0x4d7dd4,%esi
mov 4(%esi),%ecx
imul $28,%ecx,%ecx
add $8,%ecx
call trace_bytes
.ifdef ORDERS_LOOP
.irp addr,0x858514,0x78bd70,0x66d418,0x6dd208,0x83a3f4,0x8042fc,0x4e12d4,0x4e164c,0x66ccf0,0x834f94
region \addr,2
.endr
region 0x6df160,80
region 0x671a20,2688
.irp addr,0x6729b0,0x8464ee,0x4c1dcc,0x4c1dd0,0x4c1fc8,0x4c1fcc
region \addr,2
.endr
.irp addr,0x4c1fd0,0x4c1fd4,0x4e0d08,0x4e146c,0x4e0d44,0x4e0eb0
region \addr,4
.endr
region 0x190348,4
.irp addr,0x7ffe50,0x4b65e8,0x4b65ec,0x4b6600,0x4b6604,0x4b6628,0x4b662c,0x4b6630,0x716676,0x6dd270
region \addr,2
.endr
region 0x4b5660,2
mov 0x190380,%eax
test %eax,%eax
jz 1f
sub $0x3800000,%eax
1: call trace_dword
test %eax,%eax
jz 2f
mov %eax,%ecx
mov $0x3800000,%esi
call trace_bytes
movl $0,0x190380
2: region 0x7fbe44,4
region 0x9e2574,4
region 0x75ba20,128
.irp addr,0x92ab00,0x90a240,0x9d62e0,0x9d49d0
region \addr,32
.endr
region 0x8352f0,16384
region 0x8464f0,16384
region 0x6d3920,16384
region 0x773450,32768
.endif
# Beyond the first 120 full snapshots retain all scalar fields and
# draw commands, and sample full state every 16th and final frame.
mov 0x19032c,%eax
cmp $120,%eax
jbe 1f
cmp 0x190338,%eax
je 1f
cmpw $0,0x6e5a60
je 1f
test $15,%eax
.ifdef WINDOW_ORDERS
jnz window_pixels
.else
jnz 2f
.endif
1:
region 0x9d5af0,1024
region 0x5bbd40,7*32
region 0x5bdbf0,32*100
region 0x67fe10,180*1744
region 0x805df0,800*224
.ifdef WINDOW_ORDERS
window_pixels:
.endif
region 0x300000,614400
.endif
2:
.ifdef PLAY_AUDIO
call compare_sound
.endif
.ifdef NOTICE_TICK
# Only next-audio supplies the final tick on the first map.
# The B10 replays play the entire route without touching either field.
cmpl $0,0x19034c
jne 1f
mov 0x19032c,%eax
inc %eax
cmp 0x190338,%eax
jne 1f
movl $1,0x9e2d84
movl $480,0x4b56f8
1:
.endif
# End the ordinary campaigns at the actual last submission. The
# transition probes require their own termination frame and successor.
.ifndef RESTART_LOOP
.ifndef RELOAD_SLOT
.ifndef LIVE_SAVE
cmpw $0,0x6e5a60
je trace_finish
.endif
.endif
.endif
mov 0x190338,%eax
cmp %eax,0x19032c
jne continue_loop
.ifdef VICTORY_LOOP
cmpl $0,0x19034c
je change_mission
.endif
.ifdef RELOAD_SLOT
region 0x1d0000,8
region 0x805d10,4
region 0x835034,2
.endif
jmp trace_finish
continue_loop:
.ifdef ORDERS_LOOP
# Install the raw window state for the following iteration. Leave the
# old buttons, debounce words and key translation to the original.
imul $12,0x19032c,%esi
add $0x191000,%esi
.ifdef WINDOW_ORDERS
call window_orders
.else
.irp addr,0x4aea3c,0x4aea40,0x4aea44,0x4aea48
lodsw
mov %ax,\addr
.endr
mov $0x71b3e0,%edi
xor %eax,%eax
mov $128,%ecx
rep stosl
.rept 2
lodsw
test %ax,%ax
jz 1f
movw $1,0x71b3e0(,%eax,2)
1:
.endr
.endif
.endif
resume_loop:
popal
mov 0x190340,%esp
cmpw $1,0x6e5a60
push $0x41d211
ret
.ifdef LIVE_SAVE
.include "save_probe.inc"
.endif
.ifdef RELOAD_SLOT
.include "reload_slot.inc"
.endif
.include "trace_buffer.inc"
.ifdef PLAY_AUDIO
.include "play_loop.inc"
.ifdef BOOT_AUDIO
.include "wave_callbacks.inc"
.include "transition_timer.inc"
.endif
.endif
.include "start_counts.inc"
.ifdef RESUME_LOOP
.include "resume_menu.inc"
.endif
.include "setup_profile.inc"
.ifdef PROFILE_LOOP
.set profile_base,loading_base
.include "startup_profile.inc"
.endif

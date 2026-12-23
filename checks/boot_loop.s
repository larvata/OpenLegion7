# Run 0x450de0 through actual campaign selection and mission display
# in one guest. Only the adapters change on entry to 0x4515e9.
.set APP_START,1
.set BOOT_LOOP,1
.set MENU_STREAMS,1
.set base,loading_base
.macro go addr
mov $\addr,%eax
call *%eax
.endm
.macro jump addr,target
movb $0xe9,\addr
movl $(0x100020+\target-base-\addr-5),\addr+1
.endm
.include "launch_loop.s"
.include "menu_input.inc"
.include "boot_menu.inc"

boot_begin:
setup_display
movl $(0x100020+cursor-base),0xac45bc
movl $(0x100020+heap-base),0xac454c
movl $(0x100020+free_heap-base),0xac4548
movl $(0x100020+free_global-base),0xac44b4
movl $0x4000000,0x190334
movl $0x2400000,0x190308
movl $0,0x4b95fc
movl $0,0x4b9600
movl $1,0x4d7db4
movl $0x190104,0x4d7dc0
movl $0x200000,0x4d7db0
movl $0x200000,0x4d7dc8
movl $1,0x19033c
movw $320,0x4aea3c
movw $240,0x4aea40
movb $'C',0x507360
movl $1,0x4d85d4
movl $1,0x4d85d8
movl $(0x100020+boot_clock-base),0xac4658
jump 0x49c410,open_files
jump 0x476aa0,boot_input
jump 0x4515e9,boot_selected
push $0x1f
push $0x7e0
push $0xf800
push $0x3d00000
go 0x495d70
add $16,%esp
movl $0x200000,0x3c00000
.ifdef BOOT_AUDIO
call init_sound
movl $(0x100020+set_timer-base),0xac4654
movl $1,0x190358
.endif
call boot_menu
jmp failed
boot_clock:
.ifdef BOOT_AUDIO
cmpl $0,0x1d0040
je 2f
pushal
mov $100,%eax
call advance_audio
popal
2:
.endif
addl $100,0x1d0040
mov 0x1d0040,%eax
cmp $600,%eax
jb 1f
movw $1,0x71b3e2
1: ret
boot_input:
pushal
.ifdef BOOT_AUDIO
cmpl $0,0x1d0010
je 1f
mov $50,%eax
call advance_audio
1:
.endif
call sample_input
popal
movw 0x8564ec,%ax
push $0x476aa6
ret

boot_selected:
pushal
.ifdef BOOT_AUDIO
# The scripted SDL device starts after game.start(), just as in
# the ordinary campaign sound tests. Preserve prior tick state.
movl $0,0x190358
.endif
movl $(0x100020+integers-base),0xac4484
movl $(0x100020+text-base),0xac4520
movl $(0x100020+ticks-base),0xac4658
movl $0x12345678,0x19030c
.include "launch_handoff.inc"
call allocation_trace
jmp observe_mission

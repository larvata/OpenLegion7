.code32
base:
cli
cld
fninit
jmp start
.set FILE_TABLE,0x1a0000
.include "graphic_files.inc"
.macro region addr, size
mov $\addr,%esi
mov $\size,%ecx
call trace_bytes
.endm
.macro capture_primary
push %ecx
region 0x300000,614400
.ifndef MISSION_FLOW
.ifndef FOCUS_RESTORE
mov 0x4d8a24,%esi
add $0xa5c,%esi
mov $4096,%ecx
call trace_bytes
call allocation_trace
.endif
.endif
pop %ecx
.endm
.set display_first,0x200000
.set display_second,0x200000
.include "loading_display.inc"
.macro go addr
mov $\addr,%eax
call *%eax
.endm
.macro jump addr,target
movb $0xe9,\addr
movl $(0x100020+\target-base-\addr-5),\addr+1
.endm
.macro wrap addr,target
movl $(0x100020+\target-base-\addr-5),\addr+1
.endm
start:
mov $0x3ff000,%esp
setup_display
movl $(0x100020+delay-base),0xac4490
movl $(0x100020+cursor-base),0xac45bc
movl $(0x100020+peek-base),0xac45fc
movl $(0x100020+heap-base),0xac454c
movl $(0x100020+free_heap-base),0xac4548
movl $(0x100020+global_graphics-base),0xac44b0
movl $(0x100020+free_global-base),0xac44b4
movl $0x4000000,0x190334
movl $0x2400000,0x190308
movl $0,0x4b95fc
movl $0,0x4b9600
movw $320,0x4aea3c
movw $240,0x4aea40
movl $1,0x4d7db4
movl $0x190104,0x4d7dc0
movl $0x200000,0x4d7db0
movl $0x200000,0x4d7dc8
.ifndef APP_START
movw $0,0x70db34
movw $-1,0x835034
movw $68,0x5474b0
movl $0,0x5474a4
movl $1,0x50748c
movl $0x1357,0x4b95f0
.endif
jump 0x49c410,files
.ifndef APP_START
go 0x450cb0
.endif
push $0x1f
push $0x7e0
push $0xf800
push $0x3d00000
go 0x495d70
add $16,%esp
movl $0x200000,0x3c00000
.ifndef APP_START
pushl 0x1d0008
go 0x49c530
add $4,%esp
go 0x478d30
.endif
.ifdef FOCUS_RESTORE
.include "focus_restore.inc"
.endif
.ifdef MISSION_FLOW
.include "mission_flow.inc"
.endif
.ifdef FRONT_MENU
.include "front_menu.inc"
.endif
wrap 0x40e2ca,update
wrap 0x40e437,update
jump 0x4321f0,save
jump 0x46f780,click
region 0x1d0000,12
region 0x1d1000,264
mov 0x1d0004,%ecx
shl $4,%ecx
mov $0x1d0100,%esi
call trace_bytes
cmpl $0,0x1d0000
je load
go 0x40e340
jmp done
load:
go 0x40e1d0
done:
region 0x1d0010,20
region 0x835034,2
region 0x4dc4c8,440
region 0x4d97f0,4
region 0x190304,4
call allocation_trace
jmp trace_finish

.include "menu_input.inc"
update:
pushal
call sample_input
popal
go 0x476aa0
pushal
movzwl %ax,%eax
call trace_dword
.irp addr,0x4d97f0,0x4c4e7c,0x59e734,0x5926b0,0x4c5894,0x4c5898,0x4c5aac,0x8564ec,0x7533c8,0x1d0014,0x1d0018,0x190328,0xaa2118
region \addr,4
.endr
.irp addr,0x5926b8,0x4c4e78,0x5927a4,0x59f890,0x4c5aa0,0x4c5aa4,0x4c5aa8,0x507474,0x507488
region \addr,2
.endr
region 0x4e6f20,1
region 0x59f880,16
region 0x5926d0,200
region 0x592bb0,48000
region 0x4e6d20,256
popal
ret
click:
incl 0x1d0014
push %esi
push %ecx
lea 12(%esp),%esi
mov $20,%ecx
call trace_bytes
pop %ecx
pop %esi
ret
save:
incl 0x1d001c
mov 4(%esp),%eax
mov %ax,0x1d001e
push %esi
mov 12(%esp),%esi
1: lodsb
call trace_al
test %al,%al
jnz 1b
pop %esi
ret
delay:
.ifdef TRANSITION_AUDIO
pushal
mov 36(%esp),%eax
call advance_audio
popal
.endif
mov 4(%esp),%eax
add %eax,0x1d0020
ret $4
peek:
incl 0x190328
xor %eax,%eax
ret $20
cursor:
mov 4(%esp),%eax
movswl 0x4aea3c,%ecx
mov %ecx,(%eax)
movswl 0x4aea40,%ecx
mov %ecx,4(%eax)
mov $1,%eax
ret $4
heap:
cmpl $0x3a78,12(%esp)
jne 1f
mov $0x3c00000,%eax
ret $12
1: mov 0x190334,%eax
mov 12(%esp),%edx
add $15,%edx
and $-16,%edx
add %edx,0x190334
cmpl $0x6000000,0x190334
ja failed
ret $12
free_heap:
mov $1,%eax
ret $12
.include "global_graphics.inc"
.include "allocation_trace.inc"
files:
.ifdef TRANSITION_AUDIO
cmpl $0x46f8d8,(%esp)
je sound_file
.ifdef OPENING_AUDIO
cmpl $0x46fa8b,(%esp)
je sound_file
cmpl $0x46fabe,(%esp)
je sound_file
.endif
.endif
mov 4(%esp),%eax
cmpl $0x6d696e61,(%eax)
je video
cmpl $0x615c5c43,(%eax)
jne 2f
incl 0x1d001c
2: cmpl $0x61746164,(%eax)
jne 1f
incl 0x1d0018
1: mov $0x100320,%eax
jmp *%eax
# Every open Tease clip retains its own FILE and refill cursor.
video:
push %eax
call open_table
add $4,%esp
test %eax,%eax
jz failed
push %esi
push %edi
mov %eax,%esi
mov 0x1d0024,%eax
addl $32,0x1d0024
cmp $0x4000,%eax
jae failed
add $0x1c8000,%eax
mov %eax,%edi
mov $8,%ecx
rep movsl
pop %edi
pop %esi
ret
.include "trace_buffer.inc"
.ifdef APP_START
.include "boot_menu.inc"
.endif

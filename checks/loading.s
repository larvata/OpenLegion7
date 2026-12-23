.code32
loading_base:
cli
cld
jmp start
.set FILE_TABLE,0x1a0000
.include "graphic_files.inc"
.include "fog_heap.inc"
.macro region base, size
mov $\base,%esi
mov $\size,%ecx
call trace_bytes
.endm
.macro capture_primary
region 0x90a278,4
region 0xa06f9c,4
region 0x4aebdc,2
cmpl $70,0x190304
jae 2f
region 0x300000+375*1280,10*1280
jmp 3f
2:
region 0x300000,614400
3:
.endm
.include "loading_display.inc"
.include "startup_input.inc"
# GlobalAlloc for banks that miss the contiguous arena.
.org 0x6400
mov 0x190308,%eax
mov 8(%esp),%ecx
add %ecx,0x190308
cmpl $0x3800000,0x190308
ja failed
ret $8
# Record Sleep arguments in sequence with the primary unlocks.
.org 0x6500
push %esi
mov $0xe9,%dx
lea 8(%esp),%esi
mov $4,%ecx
call trace_bytes
pop %esi
ret $4
.org 0x6540
# GetTickCount, one value per scenario
mov 0x19030c,%eax
ret
.macro dirty base, size
mov $\base,%edi
mov $(\size / 4),%ecx
rep stosl
.endm
# Use the same spans to seed and inspect sparse writes.
.include "mission_layers.inc"
.macro command_spans action
\action 0x66d910,256
\action 0x9d63b0,512
\action 0x9d49f0,4096
\action 0x671a20,2688
\action 0x79fdf0,360448
\action 0xa55c00,512
\action 0xa549f0,512
\action 0xa539f0,4096
\action 0xa54c00,4096
\action 0xa239f0,196608
\action 0xa55e00,512
\action 0xa56010,4096
\action 0x9e2db0,512
\action 0x9e6400,12
.endm
.macro team_inputs level, bonus
movw $\level,0x8046ec
movw $\bonus,0x507480
mov $0xa5a5a5a5,%eax
team_spans dirty
.endm
.macro prepare_starts frame_size
# Seed the two uninitialized locals copied from slot zero on the M path.
movl $0x13572468,0xc4-\frame_size(%esp)
movl $0x24681357,0x54-\frame_size(%esp)
mov $0xa5a5a5a5,%eax
dirty 0x6dd210,28
dirty 0x6dd250,28
.endm
start:
movl $(0x100020+setup_directory-loading_base),0xac4518
movl $(0x100020+setup_integer-loading_base),0xac4484
movl $(0x100020+strings-loading_base),0xac4520
movb $0xe9,0x403d6f
mov $(0x100020+setup_stop-loading_base),%eax
sub $0x403d74,%eax
mov %eax,0x403d70
movb $0xc3,0x4169fe
movb $0xc3,0x402e07
movl $0x106560,0xac451c
movl $0x106520,0xac4490
movl $0x106420,0xac44b0
mov $0x3ff000,%esp
mov $0x450cb0,%eax
call *%eax
movl $0x00656e4f,0x9e6e80
movl $0x006f7754,0x9e6ea0
setup_display
movl $0x1c0000,0x190034
movl $0x2200000,0x190038
movl $0x190000,0x4d8a24
movl $1,0x4d7db4
movl $0,0x4b5658
movw $0,0x4d85a0
movw $1,0x4aebe0
movw $-1,0x835034
movw $3,0x8574f8
movw $1,0x4e7350
movw $1,0x507484
movl $0x2400000,0xa06fa0
movl $0x800000,0xa10c24
.irp full,1,0
mov $0x3ff400,%ebp
movl $0x3000000,0x190308
movl $0,0x190300
movl $0,0x190304
movl $0,0x90a278
movl $0,0xa06f9c
movl $0,0xa10c28
movw $0,0x4aebdc
movw $0,0x4d7df0
movl $0x190104,0x4d7dc0
movl $0x200000,0x4d7db0
movl $0x200000,0x190000
mov $0xa55a,%eax
mov $0x200000,%edi
mov $307200,%ecx
rep stosw
mov $0x1234,%eax
mov $0x2000000,%edi
mov $307200,%ecx
rep stosw
movl $\full,0x719fa4
movl $(0xfffff981+\full),0x19030c
movw $7,0x668ccc
movw $0x1234,0x4aee00
movw $7,0x507358
mov $0x9e37c0,%edi
mov $128,%ecx
movl $-1,0x4afad8
movl $-1,0x4afadc
mov $0xa5a5a5a5,%eax
rep stosl
movl $\full,0x50748c
movl $-1,0x4d8578
movl $\full,0x4b564c
movw $\full,0x5474b4
movl $\full,0x753854
movw $(3*\full),0x70db34
movl $(1-\full),0x5474a4
movw $62,0x507474
mov $0xa5a5a5a5,%eax
.irp base,0x4f7358,0x719fd0,0x804720,0x859590
mov $\base,%edi
.if \base == 0x4f7358
mov $16384,%ecx
.elseif \base == 0x804720
mov $1000,%ecx
.else
mov $100,%ecx
.endif
rep stosl
.endr
team_inputs (3+5*\full),\full
.if \full
# Mode 1 keeps the lobby sides instead of deriving them from the campaign.
mov $0x00010000,%eax
dirty 0x6df140,16
.endif
mov $0xa5a5a5a5,%eax
command_spans dirty
movw $1,0x507484
movl $0,0x92ab5c
movl $0,0x9d6330
movl $0,0x9d5ae4
# Prepare the installed map selected for this route.
movl $(2+30*\full),0x175000
prepare_layers
mov $0x40f504,%eax
call *%eax
mov $0xe9,%dx
region 0x90a278,4
region 0x190300,4
region 0x8746f0,8
region 0x4d8578,4
.irp addr,0x762f60,0x85e774,0x85e76a,0x85e768,0x80315c,0x7166a4,0x66cdc8,0x66d194
region \addr,2
.endr
.irp addr,0x853044,0x853028,0x834fb4,0x834fb2,0x7733b2,0x7733ae,0x7733d0,0x716630
region \addr,2
.endr
.irp addr,0x7166ac,0x71a2d8,0x762f54,0x8464e0,0x7ffed2,0x719f8a,0x4c1dac
region \addr,2
.endr
.irp addr,0x857500,0x66d400,0x66d3c0,0x67fdd0,0x8392f0,0x75a9e0,0x75a9d0,0x71b2f0
region \addr,12
.endr
.irp addr,0x71b310,0x753400,0x753420,0x716740,0x716760,0x66cd50,0x77b4c0,0x77b4a0
region \addr,12
.endr
region 0x9e37c0,512
region 0x83e4e0,32768
.irp addr,0x77b760,0x6dd17c,0x6df0f0,0x6df130,0x6df132,0x6df0f2,0x7ffe50,0x668ccc,0x75ba10,0x4aee00,0x803c40,0x834f88,0x83a402,0x6e5b38,0x804310
region \addr,2
.endr
.irp addr,0x834f84,0x90a27c,0x9d49c0,0x7fbe44
region \addr,4
.endr
region 0x75ba20,128
region 0x4afa58,136
.irp addr,0x6df3d4,0x852b14,0x834f90,0x858514,0x66d418,0x78bd70,0x6729b0,0x8464ee,0x716674
region \addr,2
.endr
region 0x71b5e0,20
.irp addr,0x803e60,0x803c50,0x67fda0,0x803170,0x6cc860,0x7ffe90,0x668900,0x6e5c10
region \addr,16
.endr
region 0x6ccad8,4
region 0x3ff400-0x30,4
region 0x3ff400-0x24,4
region 0x4b0ca0,40
team_results
region 0x4bb7b8,20640
region 0x4c0858,3800
region 0x4c1730,1440
region 0x4b5ee8,1600
region 0x5b4d30,6080
region 0x5b64f0,4
region 0x716d80,12800
region 0x8532e0,12800
region 0x7ffef0,12800
command_spans region
region 0x66ccf0,2
region 0x834f94,2
region 0x668910,2
region 0x83a3f6,2
region 0x67fd94,2
region 0x4af798,4
region 0x4af79c,4
region 0x9e2540,4
region 0xa239dc,4
region 0xa239d4,4
region 0xa239d8,4
region 0xa54bf0,4
region 0xa56000,4
region 0x4aea58,4
region 0x90a26c,4
region 0x668ccc,2
region 0x507474,2
region 0x4f7358,65536
region 0x716624,2
region 0x719fd0,400
region 0x804720,4000
region 0x859590,400
region 0x4afbe4,4
region 0xaa2120,256
region 0x7568d0,65*256
region 0xa10c28,4
xor %ebx,%ebx
1:
lea 0xa10cb0(,%ebx,2),%esi
mov $2,%ecx
call trace_bytes
mov 0xa06fe0(,%ebx,4),%esi
mov 0xa0be00(,%ebx,4),%ecx
call trace_bytes
inc %ebx
cmp 0x4aebdc,%bx
jne 1b
# Resume the original PUSH, CALL and stack adjustment after the snapshot.
movw $7,0x66cd60
movw $0,0x5474a0
movb $0x50,0x416907
prepare_starts 0x220
mov $3,%eax
mov $0x416907,%edx
call *%edx
movb $0xc3,0x416907
mov $0xe9,%dx
region 0x67fe10,180*1744
region 0x805df0,800*224
region 0x773450,32768
region 0x8352f0,16384
region 0x67bd90,16384
region 0x84a500,32768
region 0x6df710,6000
region 0x6e5c50,6000
region 0x6e4e80,3000
region 0x6d3920,16384
region 0x8464f0,16384
region 0x78bdd0,16384
region 0x668cf0,16384
region 0x70e620,16384
region 0x66da10,16384
region 0x672d80,32768
region 0x6cc850,4
region 0x665680,4
region 0x5bdbf0,30000
region 0x5bbd40,224
team_results
region 0x66cd60,2
region 0x507474,2
region 0x4f7358,65536
region 0x7f7e30,16384
region 0x7fbe50,16384
region 0x668cce,2
sample_input \full
.if \full
mov $0x495ba0,%eax
call *%eax
.endif
.endr
movl $-1,0x175000
movb $0xc3,0x4166c1
# Exercise the two-team campaign, multiplayer and signed arithmetic.
.macro extra_rows players,level,bonus,seed
movw $\players,0x803c40
movw $2,0x834f88
movw $1,0x5474b4
movl $0,0x719fa4
movw $7,0x507484
movl $\seed,0x90a27c
team_inputs \level,\bonus
mov $0x415d3e,%eax
call *%eax
mov $0xe9,%dx
team_results
region 0x3ff400-0x30,4
region 0x3ff400-0x24,4
.endm
extra_rows 1,5,1,1020
extra_rows 2,6,1,0
extra_rows 1,-7,-1,97
extra_rows 1,32767,1,200
movb $0xc3,0x415ea3
# Keep campaign table changes across the difficulty boundaries.
movw $1,0x5474b4
movl $0,0x719fa4
.irp difficulty,2,3,6,7
movw $\difficulty,0x507484
mov $0x415d3e,%eax
call *%eax
mov $0xe9,%dx
region 0x3ff400-0x30,4
region 0x4b0ca0,40
.endr
# Stop isolated deals before the next stage reuses the scratch locals.
movb $0xc3,0x415d3e
# Re-enter the deal with EAX zero as left by 0x415779.
.macro deal side, mission, players, terrain, mode
movw $\side,0x5474b4
movw $\mission,0x8574f8
movw $\players,0x803c40
movw $\terrain,0x70db34
movl $\mode,0x719fa4
movw $3,0x834f88
movw $1,0x668ccc
movl $63,0x4afad8
mov $0x75ba20,%edi
mov $64,%ecx
mov $-1,%eax
rep stosw
xor %eax,%eax
mov $0x415785,%edx
call *%edx
mov $0xe9,%dx
region 0x75ba20,128
region 0x4afad8,8
.endm
deal 0,2,1,0,0
deal 0,4,1,0,0
deal 1,3,1,0,0
deal 1,2,1,0,0
deal 1,2,1,3,0
# Test wrap, exclusion, single-player substitutions and duplicate handling.
movw $23,0x4afa58+126
.irp i,0,1,2,3,4,5,6,7,8,9,10,11,12
movw $5,0x4afa58+2*\i
.endr
movw $15,0x4afa58
movw $11,0x4afa58+2
movw $17,0x4afa58+8
movw $18,0x4afa58+14
deal 1,3,1,0,1
movw $42,0x4afa58
movw $45,0x4afa58+2
deal 0,2,2,0,0
movw $5,0x4afa58
movw $5,0x4afa58+2
movw $5,0x4afa58+8
movw $5,0x4afa58+14
deal 0,1,1,0,0
region 0x3ff400-0x2b0,320
region 0x3ff400-0x24,4
movl $0x12345678,0x4d97f0
movl $1023,0x90a27c
movl $513,0x9d49c0
.macro setup_case side,number,players,mode,tech,cash,variant
movw $\side,0x5474b4
movw $\players,0x803c40
movl $\mode,0x719fa4
movl $\tech,0x9d6330
movl $\cash,0x9d5ae4
movl $\variant,0x92ab5c
mov $0xa5a5a5a5,%eax
dirty 0x7533e0,32
dirty 0x70db80,160
dirty 0x83a350,160
movw $7,0x834f88
movw $2,0x668ccc
movw $20,0x80315c
movw $15,0x7166a4
prepare_starts 0x21c
push $\number
mov $0x403350,%eax
call *%eax
add $4,%esp
.endm
.irp side,0,1
.irp n,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
setup_case \side,\n,1,0,0,0,0
.endr
.endr
.irp n,1,2,3,4,5,6,7,8,9
setup_case 0,\n,1,1,0,0,0
.endr
setup_case 1,1,2,0,1,1,0
setup_case 1,2,3,0,2,2,0
setup_case 1,3,1,1,3,3,0
setup_case 1,4,1,1,2,4,2
jmp trace_finish
.include "start_counts.inc"
.include "setup_profile.inc"
.include "trace_buffer.inc"

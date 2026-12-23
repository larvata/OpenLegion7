.code32
cli
cld
mov $0x3ff000,%esp
jmp start
.include "graphic_files.inc"
start:
movl $1,0x4b5658
movw $-1,0x835034
movw $63,0x507474
mov $0x4f7358,%edi
mov $16384,%ecx
mov $0xa5a5a5a5,%eax
rep stosl
movl $0x190000,0x4d8a24
movl $0x200000,0x190000
movl $11,0x190010
movl $5,0x190014
movl $5,0x19001c
movl $6,0x190020
movl $0,0x190028
movl $5,0x19002c
movl $0x1c0000,0x190034
movl $0x200000,0x190038
.macro dump base,size
mov $\base,%esi
mov $\size,%ecx
call trace_bytes
.endm
.macro load terrain,mission,arena,capacity
movw $\terrain,0x70db34
movw $\mission,0x8574f8
movw $\arena,0xa06fd0
movl $0x300000,0xa06fa0
movl $32,0xa06f9c
movl $\capacity,0xa10c24
movl $0,0xa10c28
movw $0,0x4aebdc
movl $0x12345678,0x4afbe4
mov $0x40ff40,%eax
call *%eax
mov $0xe9,%dx
dump 0xa134e0,16
dump 0x7ffe50,2
dump 0x507474,2
dump 0x4afbe4,4
dump 0x4dd918,13
dump 0x4dabc0,4
dump 0xa133c0,4
dump 0xa06f9c,4
dump 0xa10c28,4
dump 0x4aebdc,2
dump 0xa10cb0,2
dump 0xa06fe0,4
dump 0xa0be00,4
dump 0x66cd44,4
mov 0x66cd44,%esi
mov $768,%ecx
call trace_bytes
dump 0x549380,768
dump 0x550688,768
dump 0x549688,12288
dump 0x1c0000,8192
dump 0x200000,262144
# Continue after the first snapshot and repeat 0x493b60 with live buffers.
movw $0,0x4d7df0
movb $0x83,0x4100ca
mov $0x4100ca,%eax
call *%eax
movb $0xc3,0x4100ca
mov $0xe9,%dx
dump 0x4aebdc,2
dump 0xa10c28,4
dump 0x4d7df0,2
dump 0x4d7dec,4
dump 0xaa2684,4
dump 0xaa210c,4
dump 0x6688f4,4
dump 0xaa2690,256
dump 0xaa2580,256
dump 0xaa2470,256
dump 0xaa2260,512
dump 0x4dd918,13
dump 0xa133c0,4
mov 0x6688f4,%esi
mov $262144,%ecx
call trace_bytes
mov $0x410141,%eax
call *%eax
mov $0xe9,%dx
dump 0x4aebdc,2
dump 0xa10c28,4
dump 0x6688f4,4
.endm
load 0,1,0,0
load 1,3,1,801
load 2,2,1,800
load 2,3,1,799
load 2,9,1,801
load 2,12,0,0
load 3,12,1,801
# With an inactive surface the previous 16 palettes must survive.
movl $0,0x190000
load 1,1,1,400000
mov $0xe9,%dx
dump 0x4f7358,65536
jmp trace_finish
.include "trace_buffer.inc"

.code32
cli
cld
mov $0x3ff000,%esp
mov $0x3ff400,%ebp
movl $1,0x4b5658
movl $1021,0x9d49c0
movl $1013,0x90a27c
movw $0,0x4aebe0
movw $7,0x507484
movw $0x8123,0x507490
movw $0,0x5474a0
movw $0x4321,0x507358
movw $0xffff,0x4e7350
jmp again
.include "offset_files.inc"
.include "fresh_stream.inc"
.macro region base, size, write
.if \write
mov $\base,%edi
mov $\size,%ecx
rep stosb
.else
mov $\base,%esi
mov $\size,%ecx
call trace_bytes
.endif
.endm
.macro snapshot write
region 0x4aede8,4,\write
region 0xa06fd0,2,\write
region 0x71667c,2,\write
region 0x9d6b6c,4,\write
region 0x90a278,4,\write
region 0x4af8f8,8,\write
.irp addr,0x92ab30,0x9d5a00,0x994980,0x9d49a0,0x9094e0,0x9d5ff0,0x9d6b70,0x9d5aa0,0x9d5a20,0x9d5ac0,0x9d5a70,0x9094c0,0x909510,0x92ab00,0x90a240,0x9d62e0,0x9d49d0,0x9d6310,0x90a210,0x9d6340
region \addr,32,\write
.endr
region 0x9d5a40,4,\write
.irp addr,0x9e2514,0x4af814,0x9094ac,0x90a264,0x83e4d0
region \addr,4,\write
.endr
region 0x9d6880,720,\write
region 0x9d6010,720,\write
region 0x67fe10,180*0x6d0,\write
region 0x8042d0,32,\write
region 0x87a3a0,80,\write
region 0x9d5ef0,256,\write
region 0x9e5000,5120,\write
region 0x9e3c00,5120,\write
region 0x9d93d0,10240,\write
region 0x9de410,10240,\write
region 0x9d6bd0,10240,\write
region 0x9dbc00,10240,\write
region 0xa133c0,4,\write
region 0x6df0f8,2,\write
region 0x7ffed0,2,\write
region 0x507478,2,\write
region 0x80315e,2,\write
region 0x4afbe0,4,\write
region 0x71b5f8,2,\write
region 0x7168ce,2,\write
region 0x71693e,2,\write
region 0x859528,2,\write
region 0x85952a,2,\write
region 0x754f74,2,\write
region 0x716676,2,\write
region 0x6dd270,2,\write
region 0x7533c4,2,\write
region 0x6df3d4,2,\write
region 0x83a3f2,2,\write
region 0x4af678,4,\write
region 0x668cce,2,\write
region 0x803160,2,\write
region 0x852b14,2,\write
region 0x762f62,2,\write
region 0x85e776,2,\write
region 0x773408,2,\write
region 0x83a3f0,2,\write
region 0x805a54,2,\write
region 0x79fde4,2,\write
region 0x83a402,2,\write
region 0x6e5b38,2,\write
region 0x804310,2,\write
region 0x83a400,2,\write
region 0x7733b0,2,\write
region 0x9d6300,4,\write
region 0x77b762,2,\write
region 0x8351d0,2,\write
region 0x834fb0,2,\write
region 0x716d64,2,\write
region 0x7733fc,2,\write
region 0x7554b0,2,\write
region 0x66d908,2,\write
region 0x8042fc,2,\write
region 0x834f88,2,\write
region 0x803c40,2,\write
region 0x839330,2,\write
region 0x83a344,2,\write
region 0x71b300,2,\write
region 0x87aa30,2,\write
region 0x8750f0,2,\write
region 0x879cb0,2,\write
region 0x5bd156,2,\write
region 0x666610,14,\write
region 0x8750d0,14,\write
region 0x8753d0,14,\write
region 0x875160,14,\write
region 0x665660,28,\write
region 0x8781e0,28,\write
region 0x6665f0,28,\write
region 0x5bb500,28,\write
region 0x5bbce0,84,\write
region 0x666620,1600,\write
region 0x665680,4,\write
region 0x5bdbf0,686700,\write
region 0x5bbd40,224,\write
.endm
.macro records write
region 0x4d857c,4,\write
region 0x805df0,800*0xe0,\write
region 0x67fe10,180*0x6d0,\write
region 0x716770,110,\write
region 0x835060,110,\write
region 0x6e75c0,13*0x2ef4,\write
.irp addr,0x6d3920,0x83a4d0,0x7f7e30,0x7fbe50,0x78bdd0
region \addr,16384,\write
.endr
region 0x9098b0,800,\write
.endm
again:
mov $0xa5,%al
snapshot 1
records 1
movw 0x4aebe0,%ax
shl $1,%ax
movw %ax,0x803c40
mov $0x40f504,%eax
call *%eax
pushal
mov $0xe9,%dx
snapshot 0
region 0x90a27c,4,0
region 0x9d49c0,4,0
region 0x4d97f0,4,0
# Restore MOV [0x4d857c], ESI and resume with the original registers.
movb $0x89,0x40fbff
popal
mov $0x40fbff,%eax
call *%eax
movb $0xc3,0x40fbff
mov $0xe9,%dx
records 0
cmpw $0,0x4aebe0
jne done
movw $1,0x4aebe0
movw $32767,0x507484
movw $1,0x5474a0
movw $3,0x4e7350
jmp again
done:
# Run the uninterrupted visible path through all eight flips to 0x40ff40.
movb $0x89,0x40fbff
movl $0,0x4b5658
.macro capture_primary
region 0x90a278,4,0
region 0x8746f0,8,0
.irp addr,0x4af8f8,0x9e3c00,0x9de410,0x9dbc00,0x4d857c,0x83a4d0,0x9098b0
region \addr,4,0
.endr
region 0x71b5f8,2,0
region 0x300000,614400,0
.endm
jmp visible
.include "loading_display.inc"
visible:
setup_display
.irp previous,-1,0,16,35,71,72,8
movl $0,0x190300
movl $0,0x190304
movl $0,0x4b95d8
movl $-2,0x8564ec
movl $7,0x7533c8
movw $0,0x4aea4c
movl $0,0x4d7de4
movl $0,0x4d7de8
movw $0,0x9e2570
.if \previous == -1
# Zero width on the first update. No device, no surface, no IDIV.
movl $0,0x4d8a24
movl $0,0x4d7db4
.else
movl $0x190000,0x4d8a24
movl $1,0x4d7db4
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
mov $0x5678,%eax
mov $0x300000,%edi
mov $307200,%ecx
rep stosw
.endif
.if \previous == 8
movw $1,0x9e2570
.endif
.if \previous == 16
movl $-2,0x4d7de4
movl $3,0x4d7de8
.endif
.if \previous == 35
movl $1,0x4d7de4
movl $-2,0x4d7de8
.endif
.irp addr,0x4af8f8,0x9e3c00,0x9de410,0x9dbc00,0x4d857c,0x83a4d0,0x9098b0
movl $0xa5a5a5a5,\addr
.endr
movw $0xa5a5,0x71b5f8
movl $\previous,0x90a278
mov $0x40f504,%eax
call *%eax
mov $0xe9,%dx
region 0x90a278,4,0
region 0x190300,8,0
region 0x8564ec,4,0
region 0x7533c8,4,0
region 0x8746f0,8,0
region 0x4aea4c,2,0
region 0x4b95d8,4,0
.if \previous != -1
region 0x190000,4,0
region 0x4d7dc8,4,0
.endif
.endr
jmp trace_finish
.include "trace_buffer.inc"

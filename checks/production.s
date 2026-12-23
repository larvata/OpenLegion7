.code32
cli
cld
mov $0x3ff000,%esp
.macro dump addr, count
mov $\addr,%esi
mov $\count,%ecx
call trace_bytes
.endm
.macro clear addr, count
xor %eax,%eax
mov $\addr,%edi
mov $\count,%ecx
rep stosb
.endm
movw $1,0x668ccc
movw $1,0x4aee00
movw $2,0x834f88
movw $2,0x83a402
movw $1,0x71667c
movw $0,0x6e5a60
movw $4,0x6df0f8
movw $3,0x803c48
movw $0,0x507484
movw $0,0x4d85a0
movw $1,0x6df144
.irp team,1,2
movw $39,0x773440+2*\team
movw $58,0x77b460+2*\team
movw $42,0x77b470+2*\team
movw $63,0x77b480+2*\team
.endr
mov 0x180000,%eax
call trace_dword
next:
clear 0x67fe10, (0x6d0*180)
clear 0x671a20, (64*42)
clear 0x668cf0, 16384
clear 0x70e620, 16384
clear 0x6df1b0, 500
clear 0x66d1a0, 512
clear 0x4e0b98, 256
clear 0x773410, 38
.irp addr,0x66ccf0,0x668910,0x83a400,0x773408,0x805a54,0x83a3f0,0x8350e0,0x859526,0x71b332,0x71b334,0x6e5b38
movw $0,\addr
.endr
.irp addr,0x4af798,0x4af79c,0x9e2d80,0x4b5bb8
movl $0,\addr
.endr
movl $-1,0x4b5650
movl $-1,0x4b5bb0
movl $-1,0x4b5bb4
mov 0x180004,%esi
push %esi
mov $(24+3*224+16384),%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
movzwl 14(%esi),%ebx
mov (%esi),%eax
mov %eax,0x834a00(,%ebx,4)
mov 4(%esi),%eax
mov %eax,0x6df3b0
mov 8(%esi),%ax
.irp addr,0x70db60,0x6dd2a0,0x719f90,0x6dd180,0x8046d0,0x66d8f0
mov %ax,\addr(,%ebx,2)
.endr
mov 10(%esi),%ax
mov %ax,0x804700(,%ebx,2)
mov 12(%esi),%ax
mov %ax,0x7733fe
mov 16(%esi),%al
mov $0x6d3920,%edi
mov $16384,%ecx
rep stosb
mov 18(%esi),%ax
mov %ax,0x834f94
mov 20(%esi),%ax
mov %ax,0x803c40
add $24,%esi
mov $0x805df0,%edi
mov $(3*224/4),%ecx
rep movsl
mov $0x8352f0,%edi
mov $4096,%ecx
rep movsl
push $0
mov $0x459a80,%eax
call *%eax
add $4,%esp
dump 0x805df0, (3*224)
mov 0x834a00(,%ebx,4),%eax
call trace_dword
.irp addr,0x70db60,0x6dd2a0,0x719f90,0x6dd180,0x8046d0,0x66d8f0,0x71b330
movzwl \addr(,%ebx,2),%eax
call trace_dword
.endr
.irp addr,0x66ccf0,0x668910,0x83a400,0x773408,0x805a54,0x83a3f0,0x8350e0,0x859526,0x6e5b38
movzwl \addr,%eax
call trace_dword
.endr
.irp addr,0x4af798,0x4af79c,0x9e2d80,0x4b5650,0x4b5bb0,0x4b5bb4,0x4b5bb8
mov \addr,%eax
call trace_dword
.endr
dump 0x671a20, (64*42)
dump 0x773410, 38
dump 0x6df1b0, 500
dump 0x66d1a0, 512
dump 0x4e0b98, 256
dump 0x668cf0, 16384
dump 0x70e620, 16384
mov $0x67fe18,%ebx
1:
mov (%ebx),%eax
call trace_dword
add $0x6d0,%ebx
cmp $(0x67fe18+180*0x6d0),%ebx
jb 1b
decl 0x180000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

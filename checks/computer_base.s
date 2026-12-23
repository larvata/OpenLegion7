.code32
cli
cld
mov $0x3ff000,%esp
.macro dump addr,count
mov $\addr,%esi
mov $\count,%ecx
call trace_bytes
.endm
.macro fill addr,count,value=0
mov $\addr,%edi
mov $\count,%ecx
mov $\value,%al
rep stosb
.endm
movw $1,0x668ccc
movw $1,0x75ba10
movw $1,0x803c40
movw $6,0x834f88
movw $1,0x4aee00
movl $1,0x719fa4
movw $0,0x71667c
movw $3,0x803c48
movw $0,0x4d85a0
movw $0,0x507484
movw $0,0x6e5a60
movw $0,0x4adb30
movw $-1,0x6e5b38
movw $1,0x87aa30
movl $1,0x6df3b0
movw $20,0x80315c
movw $15,0x7166a4
movl $0,0x665680
dump 0x180000,4
next:
.irp addr,0x668cf0,0x70e620,0x78bdd0,0x8464f0,0x6d3920
fill \addr,16384
.endr
fill 0x773450,32768
fill 0x71b600,1040
fill 0x805df0,224
fill 0x716d70,16,255
fill 0x4e0ae0,102,0x47
fill 0x4e0938,102,0x46
fill 0x4e0a00,204,0x45
movw $-1,0x804310
movw $0,0x83a402
movw $0,0x4b5b78
movw $0,0x507488
movl $0,0x8564ec
mov 0x180004,%esi
push %esi
mov $16,%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
mov (%esi),%eax
mov %eax,0x9d49c0
mov %eax,0x90a27c
movzwl 4(%esi),%eax
mov %eax,0x83e4d0
movzwl 6(%esi),%ebx
mov %bx,0x879cb0
movl $3,0x8781e0(,%ebx,4)
movl $4,0x665660(,%ebx,4)
movl $10,0x5bb500(,%ebx,4)
movw $0,0x875160(,%ebx,2)
movw $88,0x8753d0(,%ebx,2)
movw $0,0x85e7d0(,%ebx,2)
movw $0,0x716640(,%ebx,2)
movw $0,0x716660(,%ebx,2)
movw $55,0x7f7df0(,%ebx,2)
movw $56,0x70d840(,%ebx,2)
movw $57,0x70d860(,%ebx,2)
movw $58,0x70db40(,%ebx,2)
movw $0,0x773440(,%ebx,2)
movw $0,0x77b460(,%ebx,2)
movw $0,0x77b470(,%ebx,2)
movw $0,0x77b480(,%ebx,2)
movl $250000,0x834a00(,%ebx,4)
imul $80,%ebx,%eax
movw $0,0x853050(%eax)
mov 8(%esi),%ax
mov %ax,0x6df140(,%ebx,2)
mov 12(%esi),%ax
mov %ax,0x716642
mov 14(%esi),%ax
mov %ax,0x716662
movw $1,0x66ccf2
movzwl 10(%esi),%edx
cmp $1,%edx
ja 1f
fill 0x8352f0,16384,1
test %edx,%edx
jne 3f
movw $0,0x66ccf2
jmp 3f
1:
fill 0x8352f0,16384,3
# Available areas are 16, 12 or 8 cells square.
shl $2,%edx
mov $24,%eax
sub %edx,%eax
mov %eax,%edx
mov $(0x8352f0+46*128+46),%edi
mov %edx,%ebp
2:
mov %edi,%esi
mov %edx,%ecx
mov $1,%al
rep stosb
lea 128(%esi),%edi
dec %ebp
jnz 2b
3:
mov $0x447d80,%eax
call *%eax
dump 0x4e0ae0,102
dump 0x4e0938,102
dump 0x4e0a00,204
.irp addr,0x5bcd74,0x9d49c0,0x90a27c,0x8564ec
dump \addr,4
.endr
.irp addr,0x879cb0,0x804310,0x83a402,0x66ccf2
dump \addr,2
.endr
.irp addr,0x85e7d0,0x716640,0x716660,0x7f7df0,0x716d70,0x70d840,0x70d860,0x70db40,0x773440,0x77b460,0x77b470,0x77b480,0x875160
movzwl \addr(,%ebx,2),%eax
call trace_dword
.endr
mov 0x834a00(,%ebx,4),%eax
call trace_dword
dump 0x805df0,224
dump 0x71b600,1040
dump 0x773450,32768
.irp addr,0x8352f0,0x8464f0,0x78bdd0,0x668cf0,0x70e620
dump \addr,16384
.endr
decl 0x180000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

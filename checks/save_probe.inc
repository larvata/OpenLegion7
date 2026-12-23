# Real SaveGame/LoadGame calls. Only CRT open/close and DeleteFileA
# are replaced here. The six memory streams are supplied in save.py.
.set slot,0x1d0070
.set variant,0x1d0074
.set raw_slot,0x5000000
.set encoded_slot,0x5400000
.set expanded_slot,0x5800000
.set save_table,0x1d1000
.macro slot_region address,size
mov $\address,%esi
mov $\size,%ecx
call trace_bytes
.endm

save_test:
movb $0xe9,0x49c410
movl $(0x100020+slot_open-loading_base-0x49c415),0x49c411
movb $0xe9,0x49c330
movl $(0x100020+slot_close-loading_base-0x49c335),0x49c331
movl $(0x100020+slot_delete-loading_base),0xac4550
slot_region variant,4
.ifdef LIVE_SAVE
slot_region 0x4aebdc,2
movzwl 0x4aebdc,%ecx
shl $2,%ecx
mov $0xa06fe0,%esi
call trace_bytes
.endif
pushl $0x1d0080
pushl slot
movl $0x4321f0,%eax
call *%eax
add $8,%esp
slot_region 0x83a404,4
slot_region 0x5acd20,32768
slot_region raw_slot,0x239d7a
mov 0x1d0120,%eax
sub $encoded_slot,%eax
mov %eax,0x1d0164
call trace_dword
mov %eax,%ecx
mov $encoded_slot,%esi
call trace_bytes

# Erase all 310 destinations. The loader must supply every byte.
movl $save_table,%ebx
1:
mov (%ebx),%edi
mov 4(%ebx),%ecx
test %ecx,%ecx
jz 2f
mov $0xa5,%al
rep stosb
add $8,%ebx
jmp 1b
2:
movl $0x76543210,0x83a404
.ifndef LIVE_SAVE
movl $0x87654321,0x4d97f0
movl $0x65432109,0x9d49c0
movw $63,0x507488
.endif
movw $-10,0x83a3f2
movw $-8,0x6df3d4
movw $-7,0x71b300
movw $-6,0x852b14
mov $0x716770,%edi
mov $55,%ecx
mov $456,%ax
rep stosw
mov $0x71b5e0,%edi
mov $10,%ecx
mov $123,%ax
rep stosw
cmpl $1,variant
jne 1f
movb $0x23,encoded_slot
1:
cmpl $2,variant
jne 1f
movb $0x23,encoded_slot+0x15
1:
pushl slot
movl $0x433a60,%eax
call *%eax
add $4,%esp
cmpl $3,variant
je after_codec
slot_region 0x5acd20,32768
slot_region expanded_slot,0x239d7a
after_codec:
call state_spans
slot_region 0x83a404,4
slot_region 0x4d97f0,4
slot_region 0x9d49c0,4
slot_region 0x507488,2
.irp addr,0x6df3d4,0x7733b0,0x83a3f2,0x83a400,0x71b300,0x852b14
slot_region \addr,2
.endr
slot_region 0x716770,110
slot_region 0x71b5e0,20
slot_region 0x6e0e80,16384
slot_region 0x85a760,16384
slot_region 0x4e7358+63*1024,16
slot_region 0x4e7358,16
slot_region 0x1d0000,12
ret
state_spans:
mov $save_table,%ebx
1:
mov (%ebx),%esi
mov 4(%ebx),%ecx
test %ecx,%ecx
jz 2f
call trace_bytes
add $8,%ebx
jmp 1b
2:
ret
slot_open:
push %esi
mov 8(%esp),%esi
1:
call trace_byte
cmpb $0,-1(%esi)
jne 1b
mov 12(%esp),%esi
mov $2,%ecx
call trace_bytes
pop %esi
mov 0x1d0000,%eax
incl 0x1d0000
cmpl $3,%eax
jne 1f
cmpl $3,variant
je missing_slot
1:
cmpl $5,%eax
jne 2f
cmpl $4,variant
je missing_slot
cmpl $6,variant
jne 2f
# On temporary reopen, vary repeated spans independently. Also jam
# the radar to exercise its random draws at 0x41e7c1.
pushal
mov $save_table,%ebx
mov $expanded_slot+24,%esi
mov $1,%eax
3:
mov (%ebx),%edx
test %edx,%edx
jz 9f
.irp address,0x8574f8,0x4afa58,0x6df160,0x834a80,0x6df3b0
cmp $\address,%edx
je 4f
.endr
cmp $0x90a27c,%edx
jne 5f
movl $729,(%esi)
5:
cmp $0x4af678,%edx
jne 6f
movl $1,(%esi)
6:
cmp $0x7f7e30,%edx
jne 7f
push %eax
mov %esi,%edi
mov $16384,%ecx
mov $23,%al
rep stosb
pop %eax
jmp 7f
4:
mov %ax,(%esi)
7:
add 4(%ebx),%esi
add $8,%ebx
inc %eax
jmp 3b
9:
popal
2:
shl $5,%eax
add $0x1d0100,%eax
ret
missing_slot:
xor %eax,%eax
ret
slot_close:
incl 0x1d0004
xor %eax,%eax
ret
slot_delete:
incl 0x1d0008
mov $1,%eax
ret $4

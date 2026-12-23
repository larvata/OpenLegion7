# GetCurrentDirectoryA, GetPrivateProfileIntA and GetPrivateProfileStringA.
.org 0xf000
setup_directory:
mov 8(%esp),%eax
movl $0x005c3a43,(%eax)
mov $3,%eax
ret $8
setup_integer:
push %esi
push %edi
mov $0x170000,%eax
1:
cmpb $0,(%eax)
je failed
mov 12(%esp),%esi
mov %eax,%edi
call same_string
je 2f
add $256,%eax
jmp 1b
2:
mov $0x174000,%edx
add $32,%eax
3:
cmpb $0,(%edx)
je failed
mov 16(%esp),%esi
mov %edx,%edi
call same_string
je 4f
add $32,%edx
add $4,%eax
jmp 3b
4:
mov (%eax),%eax
cmp $0x80000000,%eax
jne 5f
mov 20(%esp),%eax
5:
pop %edi
pop %esi
ret $16
.include "same_string.inc"
setup_string:
# No BAvail or VAvail keys in the installed sections.
push %esi
push %edi
mov 20(%esp),%esi
mov 24(%esp),%edi
mov $17,%ecx
rep movsb
pop %edi
pop %esi
mov $16,%eax
ret $24
setup_stop:
mov %esi,0x175004
mov $0xe9,%dx
lea 0x28(%esp),%esi
mov $4,%ecx
call trace_bytes
lea 0xe4(%esp),%esi
mov $4,%ecx
call trace_bytes
lea 0x74(%esp),%esi
1:
lodsb
call trace_al
test %al,%al
jne 1b
region 0x71667c,2
region 0x83e4d0,4
region 0x6cdf10,2
region 0x50747c,2
region 0x8046ec,2
region 0x507484,2
region 0x70db80,160
region 0x83a350,160
region 0xa23500,4
.irp addr,0x835250,0x71a168,0x71b328,0x71b324,0x71b32c
region \addr,4
.endr
.irp addr,0x70d880,0x8040c0,0x70d830,0x67fdb0,0x66cd20
region \addr,12
.endr
region 0x6ccad8,4
region 0x834a00,32
region 0x7533e0,32
region 0x90a27c,4
region 0x9d49c0,4
region 0x4d97f0,4
lea 0x18(%esp),%esi
mov $4,%ecx
call trace_bytes
region 0x6dd210,28
region 0x6dd250,28
.irp addr,0x7168ce,0x71693e,0x859528,0x85952a,0x834f88
region \addr,2
.endr
cmpl $-1,0x175000
je profile_only
mov 0x175004,%esi
cmpw $1,0x803c40
mov $0x403d77,%eax
jmp *%eax
profile_only:
pop %ebp
pop %edi
pop %esi
pop %ebx
add $0x204,%esp
ret

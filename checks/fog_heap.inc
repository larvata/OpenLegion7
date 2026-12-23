.org 1216
# HeapAlloc reached via 0x49d370.
cmpl $25600,12(%esp)
jne failed
cmpl $0,0x181244
jne failed
movl $1,0x181244
mov $0x3a00000,%eax
ret $12
.org 1280
cmpl $0x3a00000,12(%esp)
jne failed
cmpl $1,0x181244
jne failed
movl $0,0x181244
mov $1,%eax
ret $12


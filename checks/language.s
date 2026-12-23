.code32
base:
cli
cld
mov $0x3ff000, %esp
movb $0xc3, 0x40d927 # stop at first setup call
movb $0xc3, 0x40db2d # stop at next poll
movb $0xc3, 0x40db96 # stop before release and transition
movb $0xe9, 0x49c410
movl $(0x100020+open-base-0x49c415), 0x49c411
movb $0xc3, 0x49c330
movl $(0x100020+cwd-base),0xac4518
movb $0xe9,0x402b9a
movl $(0x100020+recover-base-0x402b9f),0x402b9b
movb $0xe9,0x403433
movl $(0x100020+recover-base-0x403438),0x403434
movb $0xe9,0x404fda
movl $(0x100020+recover-base-0x404fdf),0x404fdb
movb $0xc3,0x41d40c
.set tag,0x180010
.set opens,0x180014
.set last,0x180018
.set saved,0x18001c
.macro go fn
mov $\fn,%eax
call *%eax
.endm
.macro snap addr, size
mov $\addr, %esi
mov $\size, %ecx
call trace_bytes
.endm
.macro key mask, scan, vk
mov $0x101,%ecx
testl $\mask,tag
jz 1f
decl %ecx
1:
push $((\scan << 16) | 1)
push $\vk
push %ecx
push $0
go 0x495160
.endm
go 0x450cb0
mov $0xa5a5a5a5,%eax
mov $0x592bb0,%edi
mov $12000,%ecx
rep stosl
go 0x475740
snap 0x592bb0,48000
snap 0x5926d0,200
snap 0x59e734,4
snap 0x5926b0,4
snap 0x4c5894,4
snap 0x8564ec,4
snap 0x4c4e78,2
snap 0x59ef44,2
movw $3,0x592f70
movw $10,0x592f72
movw $2,0x593330
movw $45,0x593332
movw $3,0x592bb0
movw $10,0x592bb2
snap 0x85ef60,81920
trial:
movl tag,%eax
mov %eax,%ebx
cmp $16,%eax
jne by_mask
movl $15,tag
by_mask:
key 1,0x24,0x4a
key 2,0x17,0x49
key 4,0x2f,0x56
key 8,0x12,0x45
go 0x40d919
go 0x40db44
mov %ebx,tag
snap 0x4b9608,4
snap opens,8
snap 0x592bb0,48000
snap 0x71b3e0,128
cmp $15,%ebx
jb next
snap 0x85ef60,81920
next:
incl tag
cmpl $18,tag
jl trial
movl $0,tag
paths:
mov tag,%eax
mov %eax,0x4b9608
mov %esp,saved
push $1
movl $(0x100020+after402ae0-base),0x180020
go 0x402ae0
after402ae0:
snap 0x4adab0,32
mov %esp,saved
push $1
movl $(0x100020+after403350-base),0x180020
go 0x403350
after403350:
snap 0x4ae804,32
mov %esp,saved
movl $(0x100020+after404f30-base),0x180020
go 0x404f30
after404f30:
snap 0x4ae934,32
go 0x41d3d5
snap 0x4af540,32
incl tag
cmpl $5,tag
jl paths
jmp trace_finish
recover:
# calling a midroutine entry via a stack push in this probe would clobber
# the return address. The continuation lives above the active frame.
mov saved,%esp
jmp *0x180020
cwd:
mov 8(%esp),%eax
movl $0x005c3a43,(%eax)
mov $3,%eax
ret $8
open:
incl opens
mov 4(%esp),%edx
mov %edx,last
mov $0x181000,%eax
cmp $0x4b966c,%edx
je chosen
cmp $0x4b9658,%edx
jne fail
mov $0x181040,%eax
chosen:
mov 8(%eax),%edx
mov %edx,(%eax)
mov 32(%eax),%edx
mov %edx,4(%eax)
movl $0x41,12(%eax)
ret
fail:
mov $2,%al
out %al,$0xf4
hlt

.include "trace_buffer.inc"

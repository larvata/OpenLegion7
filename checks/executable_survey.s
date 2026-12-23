.code32
base:
cli
cld
mov $0x3ff000,%esp
fninit
.macro go addr
mov $\addr, %eax
call *%eax
.endm
.macro plug slot, label
movl $(0x100020+\label-base),\slot
.endm
.macro trace addr, size
push %esi
mov $\addr,%esi
mov $\size,%ecx
mov $0xe9,%edx
rep outsb
pop %esi
.endm
.macro arguments count
push %esi
lea 8(%esp),%esi
mov $\count*4,%ecx
mov $0xe9,%edx
rep outsb
pop %esi
.endm
.macro result
mov %eax,0x180000
trace 0x180000,4
.endm
plug 0xac4474,heap_create
plug 0xac454c,heap_alloc
plug 0xac4548,heap_free
plug 0xac4664,killtimer
plug 0xac4654,maketimer
plug 0xac45f0,getmenu
plug 0xac45c8,checkitem
movl $0x1a0000,0x180004
movl $0x33,0x180008
go 0x4a20d0
trace 0xac2ae4,4
.irp size,0,8,0xffffffe0,0xffffffe1
push $\size
go 0x49d370
add $4,%esp
result
push %eax
go 0x49d3f0
add $4,%esp
.endr
.irp size,40,0x10000000,0x10000001
push $16
push $\size
go 0x49deb0
add $8,%esp
result
push %eax
go 0x49d3f0
add $4,%esp
.endr
.irp n,0,1,2,3
fldcw (0x100020+cw-base+2*\n)
.irp v,0,1
fldl (0x100020+args-base+8*\v)
go 0x49cae0
mov %eax,0x180010
mov %edx,0x180014
fnstcw 0x180018
trace 0x180010,10
.endr
.endr
.irp key,0x9c55,0x9c56,0x9c57
pushl $0
pushl $(\key+0x12340000)
pushl $0x111
pushl $0x124
go 0x495160
result
trace 0x4d85b4,4
.endr
pushl $0x181000
go 0x479c60
add $4,%esp
mov %eax,0x181200
trace 0x181070,8
pushl $0x1d0
pushl $0x3d
pushl $0x181200
go 0x479160
add $12,%esp
trace 0x181200,24
mov 0x181204,%ebx
mov 0x2c(%ebx),%eax
result
pushl $0x181200
go 0x479230
add $4,%esp
trace 0x181200,24
mov $1,%al
out %al,$0xf4
hlt
heap_create:
arguments 3
mov $0x1111,%eax
ret $12
heap_alloc:
arguments 3
mov 0x180004,%eax
addl $0x4000,0x180004
ret $12
heap_free:
arguments 3
mov $1,%eax
ret $12
killtimer:
arguments 1
xor %eax,%eax
ret $4
maketimer:
arguments 5
incl 0x180008
movl 0x180008,%eax
ret $20
getmenu:
arguments 1
mov $0x125,%eax
ret $4
checkitem:
arguments 3
xor %eax,%eax
ret $12
cw: .word 0x037f,0x077f,0x0b7f,0x0f7f
args: .double -2.75,4294967297.75
env: .long 0x100020+entry-base,0
entry: .asciz "JPEGMEM=17m"

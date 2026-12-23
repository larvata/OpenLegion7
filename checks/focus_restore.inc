movl $(0x100020+resume_sleep-base),0xac4490
movl $(0x100020+resume_time-base),0xac4658
jump 0x417214,focus_done
mov $0x3fe000,%ebp
region 0x1d0030,20
mov 0x1d0030,%eax
mov %ax,0x70db34
mov 0x1d0034,%eax
mov %ax,0x8574f8
mov 0x1d0038,%eax
mov %eax,0x4aea54
mov 0x1d003c,%eax
mov %eax,0x4aea50
mov 0x1d0040,%eax
mov %ax,0x9e2570
movl $0x3b00000,0x66cd44
movl $0x3b01000,0xaa210c
movw $1,0x4d7df0
mov $0x3b00000,%edi
mov $768,%ecx
mov $11,%eax
1: stosb
add $13,%eax
loop 1b
movl $0x3456,0x92ab24
movl $0x12340005,0x8564ec
movl $0x12340007,0x71b5f4
movl $5,0x4afbe0
movw $5,0x6df0f8
movw $-1,0x507478
push $0x417069
ret
resume_sleep:
cmpl $0,4(%esp)
jne failed
cmpw $1,0x9e2570
jne failed
incl 0x1d0044
cmpl $1,0x1d0044
jne 1f
movl $1,0x4aea54
1: cmpl $3,0x1d0044
ja failed
jne 2f
movl $0,0x4aea50
2: ret $4
resume_time:
incl 0x1d0048
mov $0xfffeabcd,%eax
ret
focus_done:
.irp addr,0x1d0044,0x1d0048,0x4aea54,0x4aea50,0x92ab24,0x8564ec,0x71b5f4,0x4afbe0
region \addr,4
.endr
.irp addr,0x6df0f8,0x507478,0x9e2570
region \addr,2
.endr
region 0x3b00000,768
cmpl $0,0x1d0048
je trace_finish
region 0xaa2690,256
region 0xaa2580,256
region 0xaa2470,256
region 0x549380,768
region 0x550688,768
region 0x549688,12288
region 0x3b01000,262144
region 0xaa2120,256
region 0x7568d0,16640
jmp trace_finish

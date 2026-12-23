# Script the linked DirectSound entry and the device and buffer methods.
# 0x190000 holds a device, primary and secondary buffer in that order.
.org 0x2000
.macro method slot, label
movl $(0x100020+\label-sample_base),\slot
.endm
.macro result id, bytes
mov $\id,%al
out %al,$0xe9
xor %eax,%eax
cmpl $\id,0x180050
sete %al
ret $\bytes
.endm
.macro dump addr, length
mov $\addr,%esi
mov $\length,%ecx
rep outsb
.endm
direct_begin:
movl $0x190100,0x190000
movl $0x190200,0x190004
movl $0x190200,0x190008
method 0x190108,release_audio
method 0x19010c,create_buffer
method 0x190110,device_caps
method 0x190118,set_level
method 0x190208,release_audio
method 0x19020c,buffer_caps
method 0x190210,get_position
method 0x19022c,lock_audio
method 0x190230,play_audio
method 0x190238,set_format
method 0x190248,stop_audio
method 0x19024c,unlock_audio
method 0x190250,restore_audio
method 0xac4654,set_timer
method 0xac4664,success4
method 0xac4660,success4
method 0xac4680,reset_wave
method 0xac4670,close_wave
movl $0,0x180050
direct_case:
mov $0x489623,%eax
call *%eax
mov $0x48944d,%eax
call *%eax
mov $0x46f539,%eax
call *%eax
movb $1,0x549366
movl $0x200000,0x549350
movl $0x240000,0x549340
movl $0x250000,0x549338
movl $0x270000,0x549348
movb $0xc3,0x270000
movl $0x280000,0x547760
movl $0x2c0000,0xa5746c
movl $0,0x54932c
movl $0,0x180044
movl $0,0x180070
movl $0x180064,0x180040
cmpl $13,0x180050
jne 1f
movl $1,0x180044
1:
movl $0,0x180068
movl $0,0xa57468
movl $0,0x4c7144
movl $0,0x547738
movl $0,0x54773c
movl $0,0xa57494
cmpl $0,0x180050
je 1f
method 0xa57494,create_audio
1:
push $44000
mov $0x4893b0,%eax
call *%eax
add $4,%esp
mov $3,%ecx
cmpl $10,0x180050
jne 1f
xor %ecx,%ecx
1:
cmpl $9,0x180050
je 2f
cmpl $11,0x180050
jne 3f
xor %ecx,%ecx
movl $7,0x180070
2:
movw $0,0x5492d7
3:
cmpl $12,0x180050
jne 1f
movw $65,0x5492d7
1:
push $250
push %ecx
push $0x1234
mov $0x486a1f,%eax
call *%eax
add $12,%esp
mov %eax,0x180048
mov $0xe9,%dx
dump 0x180048,4
dump 0x549320,4
dump 0x547751,1
dump 0x180068,4
dump 0x4c7144,4
dump 0x547738,8
cmpl $0,0xa57468
je direct_next
mov $0x2c0000,%edi
mov $8192,%ecx
mov $0x5a5a5a5a,%eax
rep stosl
mov $0x300000,%edi
mov $8192,%ecx
mov $0x77777777,%eax
rep stosl
movl $0,0x180054
direct_tick:
movl $0,0x180058
sub $20,%esp
mov $0x486294,%eax
call *%eax
mov $0xe9,%dx
dump 0x547738,8
dump 0x549324,4
dump 0x54932c,4
dump 0x547744,4
dump 0x2c0000,32768
dump 0x300000,32768
cmpl $0,0x180054
jne 1f
mov $0x40d5cb,%eax
call *%eax
1:
incl 0x180054
cmpl $5,0x180054
jb direct_tick
mov $0x486eda,%eax
call *%eax
mov $0xe9,%dx
dump 0xa57468,4
dump 0x4c7144,4
direct_next:
incl 0x180050
cmpl $14,0x180050
jb direct_case
jmp exit

reset_wave:
result 17,4
close_wave:
result 18,4
success4:
xor %eax,%eax
ret $4
set_timer:
mov 12(%esp),%eax
mov %eax,0x180068
mov $1,%eax
ret $20
create_audio:
cmpl $1,0x180050
je 1f
mov 8(%esp),%ecx
movl $0x190000,(%ecx)
1:
result 1,12
set_level:
cmpl $0x1234,8(%esp)
jne failed
cmpl $2,12(%esp)
jne failed
result 2,12
device_caps:
mov 8(%esp),%ecx
cmpl $96,(%ecx)
jne failed
movl $0,4(%ecx)
cmpl $3,0x180050
jne 1f
movl $32,4(%ecx)
1:
result 3,8
create_buffer:
mov 8(%esp),%eax
cmpl $20,(%eax)
jne failed
mov 12(%esp),%ecx
cmpl $1,4(%eax)
jne 1f
cmpl $0,8(%eax)
jne failed
cmpl $0,16(%eax)
jne failed
movl $0x190004,(%ecx)
result 4,16
1:
cmpl $0x8000,4(%eax)
jne failed
mov 0xa57488,%edx
cmp %edx,8(%eax)
jne failed
cmpl $0xa57480,16(%eax)
jne failed
movl $0x190008,(%ecx)
result 6,16
set_format:
cmpl $0xa57480,8(%esp)
jne failed
result 5,8
buffer_caps:
mov 8(%esp),%ecx
cmpl $20,(%ecx)
jne failed
movl $32768,8(%ecx)
mov $11,%al
out %al,$0xe9
xor %eax,%eax
ret $8
play_audio:
cmpl $1,16(%esp)
jne failed
result 7,16
release_audio:
mov 4(%esp),%eax
add $20,%al
out %al,$0xe9
xor %eax,%eax
ret $4
stop_audio:
result 12,4
restore_audio:
result 13,4
lock_audio:
cmpl $32768,12(%esp)
jne failed
mov $14,%al
out %al,$0xe9
cmpl $1,0x547744
jne failed
cmpl $0,0x180054
jne 4f
sub $20,%esp
mov $0x486294,%eax
call *%eax
4:
incl 0x180058
mov 0x180054,%ecx
mov $0x88780096,%eax
cmp $3,%ecx
je 1f
cmp $1,%ecx
jne 2f
cmpl $1,0x180058
je 1f
2:
mov $1,%eax
cmp $2,%ecx
je 1f
mov 16(%esp),%edx
movl $0x300000,(%edx)
mov 20(%esp),%edx
movl $32768,(%edx)
xor %eax,%eax
1:
ret $32
get_position:
mov 0x180054,%eax
imul $6500,%eax
add $29003,%eax
and $32767,%eax
mov 8(%esp),%ecx
mov %eax,(%ecx)
add $1503,%eax
and $32767,%eax
mov 12(%esp),%ecx
mov %eax,(%ecx)
result 15,12
unlock_audio:
cmpl $0x300000,8(%esp)
jne failed
cmpl $32768,12(%esp)
jne failed
result 16,20

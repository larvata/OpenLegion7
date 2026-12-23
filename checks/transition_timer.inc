# The original timeSetEvent creates a new timer for each device.
.set elapsed_ms,0x1d0080
set_timer:
.ifdef RESUME_LOOP
# 0x40dfa7 changes the rate and 0x40e175 reopens on exit.
cmpl $20,0x19032c
jne 9f
pushal
incl 0x1d22ec
region 0xa57484,4
region 0xa5748c,2
region 0xa57444,4
popal
9:
.endif
.ifdef OPENING_AUDIO
call observe_device
.endif
movl $0,elapsed_ms
movl $0,0x180018
movl $0,0x180028
mov $1,%eax
ret $20

advance_audio:
cmpb $0,0x54931b
je 1f
add %eax,elapsed_ms
mov elapsed_ms,%eax
xor %edx,%edx
mov $125,%ecx
div %ecx
sub 0x180028,%eax
jz 1f
mov %eax,%ecx
call callbacks
1: ret

.code32
cli
cld
mov $0x3ff000, %esp
mov $0x450cb0, %eax
call *%eax
mov 0x18000c,%eax
mov %eax,0x4b9608
test %eax,%eax
jz default_text
mov $0x450cb0,%eax
call *%eax
default_text:
mov 0x4b9608,%eax
call trace_dword
mov $0xe9, %dx
mov $0x85ef60, %esi
mov $81920, %ecx
call trace_bytes
movl $0x181000, 0x180004
next_map:
# Dirty each grid so a skipped clear is observable.
mov $0xa5a5a5a5, %eax
.macro dirty base, count
mov $\base, %edi
mov $(\count / 4), %ecx
rep stosl
.endm
dirty 0x6d3920, 16384
dirty 0x70e620, 16384
dirty 0x668cf0, 16384
dirty 0x672d80, 32768
dirty 0x66da10, 16384
mov 0x180004, %eax
mov (%eax), %eax
cmp $-2, %eax
je missions
cmp $0x10000, %eax
jae load_mission
mov %ax, 0x6cdf10
and $1, %eax
shl $1, %eax
mov %eax, 0x92ab5c
mov $0x402c45, %eax
call *%eax
jmp report
missions:
# Restore MOV EAX,[0x4addbc] so campaign loads proceed to terrain.
movl $0, 0x92ab5c
movb $0xa1, 0x402e07
addl $4, 0x180004
jmp next_map
load_mission:
test %eax, %eax
js done
mov %eax, %ecx
shr $16, %ecx
dec %ecx
mov %cx, 0x5474b4
movzwl %ax, %eax
mov %ax, 0x8574f8
push %eax
mov $0xa5a5a5a5, %eax
dirty 0x803e80, 480
dirty 0x7633a0, 65536
dirty 0x77b770, 65536
mov $0x402ae0, %eax
call *%eax
add $4, %esp
call terrain
call briefing
report:
mov $0xe9, %dx
.macro dump base, count
mov $\base, %esi
mov $\count, %ecx
call trace_bytes
.endm
call layers
dump 0x6d3920, 16384
dump 0x70e620, 16384
dump 0x668cf0, 16384
dump 0x672d80, 32768
dump 0x66da10, 16384
addl $4, 0x180004
jmp next_map
done:
jmp trace_finish
failed:
mov $2, %al
out %al, $0xf4
hlt

# Read-only CRT file adapters. Each directory entry holds a NUL-terminated
# path (24 bytes), length and guest address. No game addresses in file I/O.
.org 512
open_file:
mov 4(%esp), %edx
cmp $0x4b9658, %edx
jne 1f
mov $0x182040,%eax
ret
1:
cmp $0x4b966c, %edx
jne binary
mov $0x182000, %eax
ret
binary:
call lookup
ret
lookup:
push %esi
push %edi
mov $0x190000, %eax
search:
cmpb $0, (%eax)
je failed
mov %edx, %esi
mov %eax, %edi
compare:
mov (%esi), %cl
cmp (%edi), %cl
jne advance
inc %esi
inc %edi
test %cl, %cl
jne compare
pop %edi
pop %esi
ret
advance:
add $32, %eax
jmp search

.org 640
stat_file:
mov 4(%esp), %edx
call lookup
mov 8(%esp), %edx
mov 24(%eax), %ecx
mov %ecx, 20(%edx)
xor %eax, %eax
ret

.org 704
read_file:
cmpl $1, 8(%esp)
jne failed
mov 16(%esp), %edx
mov 12(%esp), %ecx
cmp 24(%edx), %ecx
jne failed
mov %ecx, %eax
push %edi
push %esi
mov 12(%esp), %edi
mov 28(%edx), %esi
rep movsb
pop %esi
pop %edi
ret

.org 800
close_file:
xor %eax, %eax
ret

.org 832
current_directory:
mov 8(%esp), %eax
movl $0x005c3a43, (%eax)
mov $3, %eax
ret $8

.org 864
profile_int:
mov 16(%esp), %edx
call lookup
mov 4(%esp), %edx
call lookup
mov 24(%eax), %eax
test %eax, %eax
jnz known_section
mov 12(%esp), %eax
ret $16
known_section:
mov 8(%esp), %edx
.macro key address, offset
cmp $\address, %edx
jne 1f
mov \offset(%eax), %eax
ret $16
1:
.endm
key 0x4ae524, 0
key 0x4ae518, 4
key 0x4ae49c, 8
key 0x4ae490, 12
key 0x4ae488, 16
key 0x4ae480, 20
jmp failed

# Called in place of the call at 0x402d94. Preserve the inputs and return
# address, then tail-call the original routine after reporting the raw data.
.org 1024
raw:
pushal
mov $0xe9, %dx
mov 0x180004, %eax
cmpl $0x10000, (%eax)
jb direct
dump 0x8574f8, 2
dump 0x8046ec, 2
dump 0x507484, 2
dump 0xa239d0, 4
dump 0x50747c, 2
direct:
call layers
popal
push $0x438f50
ret
layers:
dump 0x6cdf10, 2
dump 0x773450, 32768
dump 0x8352f0, 16384
dump 0x67bd90, 16384
dump 0x84a500, 32768
dump 0x6df710, 6000
dump 0x6e5c50, 6000
dump 0x6e4e80, 3000
dump 0x754f74, 2
dump 0xa133c0, 4
ret

terrain:
mov $0xe9, %dx
dump 0x70db34, 2
dump 0x66cd60, 2
dump 0x4adb34, 4
dump 0x4d97f0, 4
dump 0x7633a0, 65536
dump 0x77b770, 65536
dump 0x753854, 4
dump 0x6dd2d8, 8
dump 0x803e80, 480
dump 0x6df150, 2
dump 0x70d8b0, 200
dump 0x70d980, 200
dump 0x70da50, 200
dump 0x6e5b40, 200
dump 0x6e5a70, 200
dump 0xa236a0, 4
dump 0xa236b0, 400
dump 0xa23840, 400
dump 0xa23510, 400
ret

.org 1600
profile_string:
cmpl $59, 20(%esp)
jne failed
cmpl $0x4ae47c, 12(%esp)
jne failed
mov 24(%esp), %edx
call lookup
mov 4(%esp), %edx
call lookup
mov 24(%eax), %eax
# Brief1..8 key strings are eight bytes apart, in descending VA order.
mov $0x4ae474, %ecx
sub 8(%esp), %ecx
cmp $56, %ecx
ja failed
test $7, %ecx
jnz failed
push %esi
push %edi
test %ecx, %ecx
jnz copy_line
# Preserve the earlier checkpoint just before the first string write.
mov $0xe9, %dx
dump 0x803e80, 480
copy_line:
shr $3, %ecx
imul $60, %ecx, %ecx
lea 24(%eax,%ecx), %esi
mov 24(%esp), %edi
xor %ecx, %ecx
copy_byte:
lodsb
stosb
inc %ecx
test %al, %al
jnz copy_byte
lea -1(%ecx), %eax
pop %edi
pop %esi
ret $24

# 0x494a80 is a RET. Capture the first completed character at that boundary.
.org 2048
character:
cmpl $0, 0x180008
je capture
cmpl $0x40ee27, (%esp)
jne observed
test %edi, %edi
jne observed
test %esi, %esi
jne observed
capture:
pushal
call briefing_frame
popal
observed:
incl 0x180008
ret

briefing_frame:
mov $0xe9, %dx
dump 0xaa2118, 4
lea -8(%ebp), %esi
mov $4, %ecx
call trace_bytes
dump 0x200000, 614400
ret

briefing:
movl $0, 0x180008
movl $0x181800, 0x4d8a24
movl $0x200000, 0x181800
movl $640, 0x181804
movl $480, 0x181808
movl $11, 0x181810
movl $5, 0x181814
movl $5, 0x18181c
movl $6, 0x181820
movl $0, 0x181828
movl $5, 0x18182c
mov $0x3fe000, %ebp
movw $0, -2(%ebp)
movl $0x1a0300, -0x14(%ebp)
mov $0x1a0000, %eax
xor %esi, %esi
mov $0x40e87b, %edx
call *%edx
movl $20, -0xc(%ebp)
mov $0x1b0000, %eax
cmpw $0, 0x5474b4
je setup_crest
movl $55, -0xc(%ebp)
mov $0x300000, %eax
setup_crest:
lea 768(%eax), %edx
mov %edx, -0x1c(%ebp)
mov $0x40e9e5, %edx
call *%edx
mov $0xe9, %dx
dump 0x9e2980, 1024
dump 0x9e33b0, 1024
dump 0x9e2fb0, 1024
dump 0x9e2580, 1024
mov $0x21042104, %eax
dirty 0x200000, 614400
movl $0, -8(%ebp)
mov $1, %ebx
mov $0x40eac4, %edx
call *%edx
call briefing_frame
# After the post-text flip, the crest finishes its cycle before the next video.
mov $0x40eeae, %edx
call *%edx
call briefing_frame
dump 0x180008, 4
dump 0x803e80, 480
ret
.include "trace_buffer.inc"

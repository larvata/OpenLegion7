.set SWITCH_SLOT,1
.set MENU_STREAMS,1
.set RELOAD_SLOT,1
.include "launch_loop.s"

install_options:
movl $(0x100020+write_ini-loading_base),0xac44f0
movb $0xe9,0x476aa0
movl $(0x100020+option_sample-loading_base-0x476aa5),0x476aa1
ret
write_ini:
mov $1,%eax
ret $16

# The frontend releases Escape on the first menu update. Select
# Load on updates 2 and 3 and slot 3 on updates 4 and 5.
option_sample:
pushal
movw $0,0x71b3e2
mov 0x1d0010,%eax
cmp $5,%eax
jae failed
incl 0x1d0010
test %eax,%eax
je 1f
movw $320,0x4aea3c
movw $217,0x4aea40
cmp $3,%eax
jb 2f
movw $245,0x4aea40
2: and $1,%eax
mov %ax,0x4aea44
1: popal
movw 0x8564ec,%ax
push $0x476aa6
ret

switch_input:
cmpl $20,0x19032c
jne 1f
movw $1,0x71b3e2
ret
1: jb 2f
cmpl $21,0x19032c
jne failed
cmpw $3,0x835034
jne failed
cmpw $0,0x6e5a60
jne failed
mov 0x175008,%eax
mov %eax,0x175000
mov $0x17a200,%esi
mov $0x17a000,%edi
mov $120,%ecx
rep movsl
2: ret

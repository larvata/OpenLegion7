# 0x433a60 opens the same slot and the temporary stream on all five
# passes. Supply a fresh handle each time. The original codecs run.
load_read:
.ifdef SWITCH_SLOT
mov 0x1d0000,%eax
cmp $5,%eax
jae failed
movw 0x4aebdc,%cx
movw %cx,0x1d0040(,%eax,2)
.endif
incl 0x1d0000
mov $0x1d0100,%eax
jmp load_open
load_temporary:
mov $0x1d0120,%eax
jmp load_open
load_reopen:
mov $0x1d0140,%eax
load_open:
push %esi
push %edi
mov %eax,%esi
add $96,%eax
mov %eax,%edi
mov $8,%ecx
rep movsl
pop %edi
pop %esi
ret
load_delete:
incl 0x1d0004
mov $1,%eax
ret $4

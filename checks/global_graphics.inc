global_graphics:
cmpl $0,4(%esp)
jne failed
mov 0x190308,%eax
mov 8(%esp),%ecx
add %ecx,0x190308
jc failed
cmpl $0x3800000,0x190308
ja failed
incl 0x1903a0
ret $8
free_global:
mov 4(%esp),%eax
# A repeated menu close can pass null through 0x4080ca. The game
# still applies its byte counters, but there is no live allocation.
test %eax,%eax
jz 1f
cmp $0x2400000,%eax
jb failed
cmp 0x190308,%eax
jae failed
subl $1,0x1903a0
jc failed
jnz 1f
movl $0x2400000,0x190308
1: xor %eax,%eax
ret $4

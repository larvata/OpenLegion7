# Exercise both installed scalar routines and the shared converter.
scalar_cases:
# BGM11 block 533 has left 251, right 26. Distinguish row -5
# from the zeroed space after the tables in the isolated cases.
mov $0x1fec00,%edi
mov $0x12345,%eax
mov $256,%ecx
rep stosl
movb $0,0x549366
movl $0,0x19001c
scalar_mode:
mov 0x19001c,%eax
mov %al,0x547751
or $2,%al
mov %al,0x549367
mov $0x4886b6,%eax
call *%eax
movzbl 0x549367,%edx
mov $0x488847,%eax
call *%eax
mov 0x190010,%esi
add $656,%esi
mov $256,%ebp
scalar_case:
pushal
mov $0x250000,%edi
mov $72,%ecx
mov $0x0e00ffff,%eax
1:
stosl
add $0x100103,%eax
loop 1b
mov %esi,%ecx
mov 0x190010,%esi
movzbl (%ecx),%eax
test $1,%al
jz 2f
shr %esi
2:
movzwl 1(%ecx),%ebx
cmp $240,%ebp
jne 3f
testb $1,0x547751
jz 3f
mov $0x1afb,%ebx
3:
movzbl 5(%ecx),%ebp
movzbl 6(%ecx),%edx
mov %dx,0x549330
shl $16,%edx
mov 3(%ecx),%dh
mov 4(%ecx),%dl
mov $0x250000,%edi
mov %bl,%cl
sub %bh,%cl
movsbl %cl,%ecx
shl $10,%ecx
add $0x200000,%ecx
call *0x549340
mov $0x250000,%esi
mov $288,%ecx
mov $0xe9,%dx
rep outsb
movl $0x250000,0x549338
movl $0x260000,0x547772
mov $0x488e5a,%eax
call *%eax
mov $0x260000,%esi
mov %edi,%ecx
sub %esi,%ecx
mov $0xe9,%dx
rep outsb
popal
add $9,%esi
dec %ebp
jnz scalar_case
incl 0x19001c
cmpl $4,0x19001c
jb scalar_mode
ret

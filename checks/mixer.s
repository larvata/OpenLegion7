.code32
cli
cld
mov $0x3ff000,%esp
movl $0x200000,0x549350
movl $0x100820,0x549340
mov $0x180000,%esi
mov $0xe9,%dx
# Table generation in signed and unsigned modes.
tables:
lodsb
out %al,$0xe9
mov %al,0x549367
pushal
mov $0x4886b6,%eax
call *%eax
mov $0x200000,%esi
mov $0x24800,%ecx
mov $0xe9,%dx
rep outsb
popal
cmp $0x180002,%esi
jb tables

# Initial current bytes as at 0x489511 and 0x489518.
movb $128,0x5492cf
movb $128,0x5492d2
xor %ebx,%ebx
groups:
lodsl
mov %eax,0x5477c8(%ebx)
add $80,%ebx
cmp $5120,%ebx
jne groups
lodsl
mov %eax,%ebp
fade:
mov $3,%ecx
rep outsb
pushal
movzbl -1(%esi),%eax
push %eax
movzbl -2(%esi),%eax
push %eax
mov $0x489d51,%eax
cmpb $0,-3(%esi)
je 1f
mov $0x489da0,%eax
1:
call *%eax
add $8,%esp
out %al,$0xe9
mov $0x4882bf,%eax
call *%eax
mov $0xe9,%dx
mov $0x5492cf,%esi
mov $6,%ecx
rep outsb
xor %ebx,%ebx
2:
mov 0x5477b1(%ebx),%al
out %al,$0xe9
add $80,%ebx
cmp $5120,%ebx
jne 2b
popal
dec %ebp
jnz fade

lodsl
mov %eax,%ebp
gain:
pushal
mov $0x54777c,%edi
mov $80,%ecx
rep movsb
mov 1(%esi),%al
mov %al,0x549367
mov $0x488a13,%edi
cmpb $0,(%esi)
jne 3f
mov $0x488d02,%edi
3:
movl $-1,0x190000
movl $0,0x190004
mov $0x200000,%ecx
mov 0x547793,%dl
movzbl 0x547794,%ebp
xor %ebx,%ebx
call *%edi
mov $0xe9,%dx
mov $0x190000,%esi
mov $8,%ecx
rep outsb
popal
add $82,%esi
dec %ebp
jnz gain

# Let the original initializer select and install the stereo MMX routines.
push %esi
movl $0x240000,0x549340
movl $0x250000,0x549338
movl $0x260000,0x547772
movb $1,0x549366
movb $3,0x547751
mov $3,%edx
mov $0x488847,%eax
call *%eax
pop %esi
inc %esi
mov %esi,0x190010
add $656,%esi
mov $256,%ebp
pcm:
pushal
mov %esi,%ecx
mov 0x190010,%esi
add $512,%esi
mov $0x250000,%edi
push %ecx
mov $36,%ecx
rep movsl
pop %ecx
movzbl 7(%ecx),%edi
lea 0x250000(,%edi,4),%edi
mov 0x190010,%esi
movzbl (%ecx),%eax
test $1,%al
jz 4f
shr %esi
4:
movzwl 1(%ecx),%ebx
movzbl 5(%ecx),%ebp
movzbl 6(%ecx),%edx
mov %dx,0x549330
shl $16,%edx
mov 3(%ecx),%dh
mov 4(%ecx),%dl
call *0x549340
mov $0x250000,%esi
mov $144,%ecx
mov $0xe9,%dx
rep outsb
popal
pushal
mov 8(%esi),%al
mov %al,0x547751
movzbl 7(%esi),%ebx
lea 0x250000(,%ebx,4),%ebx
mov %ebx,0x549338
mov $0x488e5a,%eax
call *%eax
mov $0x260000,%ecx
sub %ecx,%edi
mov %ecx,%esi
mov %edi,%ecx
mov $0xe9,%dx
rep outsb
popal
add $9,%esi
dec %ebp
jnz pcm

# Restore POP ESI and exercise the complete music block caller.
movb $0x5e,0x488ad3
movb $0x5e,0x488d97
mov %esi,0x190014
movl $0,0x190018
block:
call load_voices
jmp mode
load_voices:
mov 0x190014,%esi
mov $0x54777c,%edi
mov $240,%ecx
rep movsl
mov $0x54777c,%edi
mov $12,%ecx
relocate:
mov 0x190010,%eax
testb $4,0x24(%edi)
jz 5f
shr %eax
5:
add %eax,8(%edi)
add %eax,12(%edi)
add %eax,16(%edi)
add $80,%edi
loop relocate
movb $12,0x5492d7
movb $0,0x5492d8
ret
mode:
movw $5000,0x549324
cmpl $40,0x190018
jb mmx_mode
mov 0x190018,%edx
sub $40,%edx
and $15,%edx
test $8,%dl
jz 9f
add $120,%edx
9:
mov %dl,0x547751
movb $0,0x549366
or $2,%dl
mov %dl,0x549367
mov $0x4886b6,%eax
call *%eax
movzbl 0x549367,%edx
jmp install_mode
mmx_mode:
movl $0x250000,0x549338
mov 0x190018,%edx
and $7,%edx
add %edx,%edx
inc %edx
test $8,%edx
jz 7f
add $120,%edx
7:
mov %dl,0x547751
and $0x85,%edx
or $2,%edx
install_mode:
mov $0x488847,%eax
call *%eax
push $4103
push $0x260000
mov $0x488e8f,%eax
call *%eax
add $8,%esp
cmpl $8,0x190018
jb output
cmpl $40,0x190018
jb effects_block
cmpl $56,0x190018
jb output
effects_block:
# Reuse the source data, exchanging music and effect selectors.
call load_voices
mov $0x5477c8,%edi
mov $12,%ecx
invert:
xorl $1,(%edi)
add $80,%edi
loop invert
movl $0x270000,0x549348
movl $44000,0x549320
movw $37,0x549324
movw $113,0x549326
mov 0x190018,%eax
cmp $56,%eax
jb mmx_effects
sub $56,%eax
test $16,%eax
setne 0x54931c
cmp $32,%eax
jae wet
xor %eax,%eax
jmp setup
mmx_effects:
sub $8,%eax
test $8,%eax
setne 0x54931c
test $16,%eax
jnz wet
xor %eax,%eax
jmp setup
wet:
mov $0x4c7c22,%edi
mov $16384,%ecx
xor %eax,%eax
rep stosl
movl $32760,0x4c7c1a
movl $0,0x4c7c1e
mov $0x100920,%eax
cmpl $88,0x190018
jb setup
movl $8250,12(%eax)
setup:
push %eax
mov $0x487116,%eax
call *%eax
add $4,%esp
push $4103
push $0x260000
mov $0x488efa,%eax
call *%eax
add $8,%esp
output:
mov $0xe9,%dx
mov $0x260000,%esi
mov $4103,%ecx
testb $1,0x547751
jz 9f
add %ecx,%ecx
9:
testb $2,0x547751
jz 8f
add %ecx,%ecx
8:
rep outsb
mov $0x549324,%esi
mov $2,%ecx
rep outsb
mov $0x54777c,%edi
mov $12,%ebp
cursors:
mov 0x190010,%eax
testb $4,0x24(%edi)
jz 6f
shr %eax
6:
sub %eax,16(%edi)
lea 16(%edi),%esi
mov $4,%ecx
rep outsb
mov 0x15(%edi),%al
out %al,$0xe9
mov 0x39(%edi),%al
out %al,$0xe9
add $80,%edi
dec %ebp
jnz cursors
cmpl $24,0x190018
jb next
cmpl $88,0x190018
jae delay_state
cmpl $40,0x190018
jae next
delay_state:
mov $0x4c7c1a,%esi
mov $8,%ecx
rep outsb
mov $4103,%ecx
mov $32760,%ebx
ring:
lea 0x4c7c22(,%ebx,2),%esi
outsb
outsb
inc %ebx
and $32767,%ebx
loop ring
next:
incl 0x190018
cmpl $120,0x190018
jb block
call scalar_cases
mov $1,%al
out %al,$0xf4
hlt

.org 2048
# Observe the dispatch registers at the entry to the sample mixer.
mov %al,0x190000
mov %bx,0x190001
sub $0x200000,%ecx
mov %ecx,0x190004
ret

.org 2304
# Synthetic callback settings for 0x487116.
.long 0,0,71,11000, 1,25, 2,30, 4,27, 7,14, 9,19, 17,8

.include "scalar_mixer.inc"

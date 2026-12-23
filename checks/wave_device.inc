# The tracker's arena and device buffers live past the graphics heap.
init_sound:
movl $(0x100020+allocate_sound-loading_base),0x4d7c28
movl $(0x100020+resize_sound-loading_base),0x4d7c2c
movl $(0x100020+free_sound-loading_base),0x4d7c30
movl $1,0x4c4620
movl $0x8000000,0x180000
mov $0x48944d,%eax
call *%eax
push $8
mov $0x489e82,%eax
call *%eax
add $4,%esp
mov %eax,0x4c462c
movl $0,0x4aebe4
movl $0,0x4c4628
movw $1,0x4d85a0
movl $44000,0x507470
movl $3,0x547498
movl $0,0x4b95f8
movw $0,0x4b95ec
movl $0xa100000,0x549350
movl $0xa140000,0x549340
movl $0xa150000,0x549338
movl $0xa170000,0x549348
movb $0xc3,0xa170000
movl $0xa180000,0x547760
movl $0xa1c0000,0xa5746c
movl $0,0xac2930
movl $0,0x180018
movl $0,0x180028
ret
allocate_sound:
# Reserve space for the allocation length. All resizes here shrink.
push %edi
mov 0x180000,%edi
mov 8(%esp),%ecx
add $16,%edi
mov %ecx,-4(%edi)
lea 15(%edi,%ecx),%eax
and $-16,%eax
cmp $0xa000000,%eax
ja failed
mov %eax,0x180000
push %edi
xor %eax,%eax
rep stosb
pop %eax
pop %edi
ret
resize_sound:
mov 4(%esp),%eax
mov 8(%esp),%ecx
cmp -4(%eax),%ecx
ja failed
mov %ecx,-4(%eax)
ret
free_sound:
ret

sound_file:
push %esi
push %edi
mov $0x1b4000,%eax
audio_lookup:
cmpl $0,(%eax)
je failed
mov 12(%esp),%esi
lea 8(%eax),%edi
1:
mov (%esi),%cl
cmp $65,%cl
jb 2f
cmp $90,%cl
ja 2f
add $32,%cl
2:
cmp (%edi),%cl
jne audio_mismatch
inc %esi
inc %edi
test %cl,%cl
jnz 1b
mov (%eax),%ecx
mov %ecx,4(%eax)
pop %edi
pop %esi
ret
audio_mismatch:
add $48,%eax
jmp audio_lookup

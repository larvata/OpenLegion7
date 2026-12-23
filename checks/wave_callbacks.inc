callbacks:
push %ecx
# Hash the whole frames already played since the preceding timer.
incl 0x180028
mov 0x180030,%esi
test %esi,%esi
jz 1f
lodsl
mov %esi,0x180030
jmp 2f
1:
mov 0xa57484,%eax
imul 0x180028,%eax
shr $3,%eax
movzwl 0xa5748c,%ecx
imul %ecx,%eax
2:
.ifdef BOOT_AUDIO
# Play the entire opening without restarting the guest. The separate
# opening-audio test emits the timers before mission entry.
cmpl $0,0x190354
jne 8f
mov %eax,0x180018
sub $20,%esp
mov $0x4864f7,%eax
call *%eax
jmp next_callback
8:
.ifdef RESUME_LOOP
incl 0x1d22fc
.endif
.endif
mov %eax,%ecx
sub 0x180018,%ecx
cmpw $4,0xa5748c
jne 6f
shr $2,%ecx
6:
xchg %eax,0x180018
xor %edx,%edx
divl 0xa57444
mov 0xa5746c,%esi
mov %esi,%ebx
add 0xa57444,%ebx
add %edx,%esi
mov $0x811c9dc5,%edi
test %ecx,%ecx
jz 4f
3:
cmpw $4,0xa5748c
je 7f
movzbl (%esi),%eax
inc %esi
jmp 8f
7:
lodsl
8:
xor %eax,%edi
imul $16777619,%edi
cmp %ebx,%esi
jb 5f
mov 0xa5746c,%esi
5:
dec %ecx
jnz 3b
4:
mov $0xe9,%dx
mov $0x180018,%esi
mov $4,%ecx
call trace_bytes
mov %edi,0x180008
mov $0x180008,%esi
mov $4,%ecx
call trace_bytes
sub $20,%esp
mov $0x4864f7,%eax
call *%eax
mov $0xe9,%dx
mov $0x547738,%esi
mov $8,%ecx
call trace_bytes
mov $0x549324,%esi
mov $4,%ecx
call trace_bytes
mov $0x54932c,%esi
mov $4,%ecx
call trace_bytes
mov $0x5492cf,%esi
mov $3,%ecx
call trace_bytes
mov $0x54931c,%esi
call trace_byte
mov 0xa5746c,%esi
mov 0xa57444,%ecx
mov $0x811c9dc5,%edi
cmpw $4,0xa5748c
jne 2f
shr $2,%ecx
1:
lodsl
xor %eax,%edi
imul $16777619,%edi
dec %ecx
jnz 1b
jmp 3f
2:
movzbl (%esi),%eax
inc %esi
xor %eax,%edi
imul $16777619,%edi
dec %ecx
jnz 2b
3:
mov %edi,0x180008
mov $0x180008,%esi
mov $4,%ecx
call trace_bytes
.ifdef TRANSITION_AUDIO
region 0x5492d2,3
mov 0xa5746c,%esi
mov 0xa57444,%ecx
call trace_bytes
.endif
next_callback:
pop %ecx
dec %ecx
jnz callbacks
ret

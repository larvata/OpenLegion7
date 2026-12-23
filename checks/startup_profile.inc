# Execute the game's directory formatting and debug reads, then 0x450de0's
# settings prefix. Leave registry, file probes and device selection to their
# own boundaries. The call at 0x450df5 seeds the actual CRT generator.
read_startup_profile:
movl $0x1f7000,0x1f6ff0
movl $(0x100020+startup_integer-profile_base),0xac4484
movl $(0x100020+startup_string-profile_base),0xac4520
movb $0xc3,0x494c05
mov $0x494b98,%eax
call *%eax
movb $0xc3,0x494dce
mov 0xac4484,%esi
xor %eax,%eax
mov $0x494d67,%ecx
call *%ecx
mov 0x190360,%eax
mov %eax,0x19030c
.ifdef APP_START
push $0
go 0x450de0
add $4,%esp
ret
.else
movb $0xe9,0x450fea
movl $(0x100020+profile_ready-profile_base-0x450fef),0x450feb
mov $0x450de0,%eax
jmp *%eax

profile_ready:
pop %ebp
pop %edi
pop %esi
pop %ebx
movl $(0x100020+integers-profile_base),0xac4484
movl $(0x100020+text-profile_base),0xac4520
region 0x4d97f0,4
region 0x190364,8
call emit_startup_profile
mov 0x190364,%eax
mov %eax,0x19030c
ret
.endif

emit_startup_profile:
.irp addr,0x4d85a0,0x507478,0x5474a0,0x507368,0x54749c
region \addr,2
.endr
region 0x507470,4
region 0x547498,4
region 0x5474b0,2
region 0x50748c,4
region 0x5474a4,4
mov $0x507370,%esi
1:
lodsb
call trace_al
test %al,%al
jne 1b
region 0x5492cf,1
region 0x5492d2,1
ret

startup_path:
.asciz "C:\\siege.ini"
startup_section:
.asciz "options"
startup_name:
.asciz "name"

# GetPrivateProfileIntA. Check the full call sequence (including default
# values) before returning the corresponding entry from the temporary INI.
startup_integer:
push %edi
push %esi
mov 0x1f6ff0,%eax
cmp $0x1f7000+13*48,%eax
jae failed
mov 12(%esp),%esi
mov %eax,%edi
call same_string
jne failed
mov 16(%esp),%esi
lea 8(%eax),%edi
call same_string
jne failed
mov 24(%esp),%esi
mov $(0x100020+startup_path-profile_base),%edi
call same_string
jne failed
mov 20(%esp),%edx
cmp 32(%eax),%edx
jne failed
addl $48,0x1f6ff0
cmpl $0,36(%eax)
je 1f
mov 40(%eax),%edx
1:
mov %edx,%eax
pop %esi
pop %edi
ret $16

# GetPrivateProfileStringA for the one player name. Keep its original case.
startup_string:
push %edi
push %esi
cmpl $0x1f7000+13*48,0x1f6ff0
jne failed
mov 12(%esp),%esi
mov $(0x100020+startup_section-profile_base),%edi
call same_string
jne failed
mov 16(%esp),%esi
mov $(0x100020+startup_name-profile_base),%edi
call same_string
jne failed
mov 32(%esp),%esi
mov $(0x100020+startup_path-profile_base),%edi
call same_string
jne failed
cmpl $256,28(%esp)
jne failed
mov 20(%esp),%esi
cmpl $0,0x1f7300
je 1f
mov $0x1f7304,%esi
1:
mov 24(%esp),%edi
mov $256,%ecx
2:
lodsb
stosb
test %al,%al
je 3f
loop 2b
jmp failed
3:
mov %edi,%eax
sub 24(%esp),%eax
dec %eax
pop %esi
pop %edi
ret $24

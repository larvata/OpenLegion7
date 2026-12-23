.set profile_base,base
.ifndef BOOT_LOOP
.include "same_string.inc"
.endif
.include "startup_profile.inc"

# Run WinMain's directory and debug reads, then 0x450de0 until the chosen
# mission (0x4515a7) or the final credit (0x451766). Install the CRT
# float conversion pointers before fscanf in the two network loaders.
boot_menu:
.ifdef OPENING_AUDIO
call init_sound
movl $(0x100020+set_timer-base),0xac4654
movl $(0x100020+cancel_timer-base),0xac4664
.endif
go 0x49cb40
mov 0x1d0008,%eax
mov %eax,0x190360
movl $(0x100020+boot_ticks-base),0xac451c
movl $(0x100020+top-base),0xac45ac
movl $(0x100020+invalidate-base),0xac45b8
movl $(0x100020+memory_status-base),0xac44ac
movl $(0x100020+local_alloc-base),0xac44fc
movl $(0x100020+no_archive-base),0xac44e4
movl $(0x100020+no_file-base),0xac44c4
movl $(0x100020+local_free-base),0xac4500
movl $0x3c20000,0x181000
jump 0x49deb0,boot_calloc
.ifndef BOOT_LOOP
wrap 0x451096,boot_audio
.endif
jmp read_startup_profile
boot_ticks:
mov 0x19030c,%eax
ret
top:
mov $1,%eax
ret $4
# 0x407f1d passes a MEMORYSTATUS with dwLength set. These probes use
# independent allocations throughout and never consult the limits.
memory_status:
mov 4(%esp),%eax
cmpl $32,(%eax)
jne failed
mov $1,%eax
ret $4
invalidate:
mov $1,%eax
ret $12
# 0x4783f0 looks for data.dat. Neither the PE resources nor the
# installation contain this archive. Leave loose file loading intact.
local_alloc:
cmpl $80,8(%esp)
jne failed
mov $0x181800,%eax
ret $8
no_archive:
cmpl $0x4aebec,8(%esp)
jne failed
cmpl $10,12(%esp)
jne failed
xor %eax,%eax
ret $12
no_file:
cmpl $0x4aebec,4(%esp)
jne failed
mov $-1,%eax
ret $28
local_free:
cmpl $0x181800,4(%esp)
jne failed
xor %eax,%eax
ret $4
# 0x477e21 and 0x477e2e allocate in zero-filled guest memory.
boot_calloc:
mov 4(%esp),%eax
imul 8(%esp),%eax
mov 0x181000,%ecx
add %eax,0x181000
jc failed
cmpl $0x3d00000,0x181000
ja failed
mov %ecx,%eax
ret
# Preserve the 0x451096 call and observe the results before its target.
boot_audio:
pushal
cmpl $0,0x4aebe4
jne failed
region 0x1d0020,4
region 0x4d97f0,4
call emit_startup_profile
popal
push $0x46f580
ret
boot_return:
pop %ebp
pop %edi
pop %esi
pop %ebx
ret

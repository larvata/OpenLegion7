.code32
cli
cld
fninit
mov $0x3ff000,%esp
mov $0x49cb40,%eax
call *%eax
movl $0x200000,0x181000
mov $0x45106d,%eax
call *%eax
mov $0xe9,%dx
.macro region base, size
mov $\base,%esi
mov $\size,%ecx
rep outsb
.endm
.include "network_tables.inc"
mov $0x200000,%esi
mov 0x181000,%ecx
sub %esi,%ecx
rep outsb
mov $1,%al
out %al,$0xf4
hlt
.include "table_files.inc"
.org 640
# calloc in unused zeroed boot memory.
mov 4(%esp),%eax
imul 8(%esp),%eax
mov 0x181000,%ecx
add %eax,0x181000
mov %ecx,%eax
ret
.org 704
add $8,%esp
ret
.include "fresh_stream.inc"

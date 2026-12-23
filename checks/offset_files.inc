.include "table_files.inc"
.org 640
# stat uses the same name lookup as fopen.
push 4(%esp)
call open_table
add $4,%esp
mov 4(%eax),%ecx
mov 8(%esp),%edx
mov %ecx,20(%edx)
xor %eax,%eax
ret
.org 704
# Keep the stream intact between the existence check and the real fread.
xor %eax,%eax
ret

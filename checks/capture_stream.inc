# 0x49d090 and the GIF library's inline putc share a writable CRT
# stream. _IOWRT | _IOSTRG | _IOYOURBUF keeps the bytes at fclose.
.macro capture_stream storage
movl $\storage,(%eax)
movl $0x100000,4(%eax)
movl $\storage,8(%eax)
movl $0x142,12(%eax)
movl $0x100000,24(%eax)
.endm

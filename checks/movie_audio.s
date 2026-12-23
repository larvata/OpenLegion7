.set MOVIE_AUDIO,1
.include "xm.s"

# Keep the original 0x40e480, WS1, XM and waveOut routines on a shared
# timeline. Only the file, display, heap, input and clock are fixtures.
.set movie_ms,0x1c0000
.set polls,0x1c0004
.set clock_reads,0x1c0008
.set movie_heap,0x1c000c
.set index,0x1c0010
.set side,0x1c0014
.set cancel,0x1c0018
.set cadence,0x1c001c

movie_file:
cmpl $0x4dda68,4(%esp)
je song_file
mov $0x1a0000,%eax
ret
song_file:
mov 0x180020,%eax
mov %eax,0x180024
mov $0x180020,%eax
ret
movie_alloc:
mov movie_heap,%eax
mov 12(%esp),%edx
add $15,%edx
and $-16,%edx
add %edx,movie_heap
cmpl $display_first,movie_heap
ja fail
ret $12
movie_free:
mov $1,%eax
ret $12
movie_peek:
incl polls
mov polls,%eax
cmp cancel,%eax
jne 1f
movw $1,0x71b3e2
1:
xor %eax,%eax
ret $20

# Consume 125 ms intervals at their original positions, including the
# fade and the first 1100 ms sleep. Closing stops the callbacks.
movie_advance:
cmpb $0,0x54931b
je 1f
mov movie_ms,%eax
xor %edx,%edx
mov $125,%ecx
div %ecx
sub 0x180028,%eax
jz 1f
mov %eax,%ecx
call callbacks
1: ret
movie_sleep:
pushal
mov 36(%esp),%eax
call trace_dword
add %eax,movie_ms
call movie_advance
popal
ret $4
movie_ticks:
pushal
mov clock_reads,%eax
incl clock_reads
test %eax,%eax
jz 2f
mov $100,%ecx
cmpl $0,cadence
je 1f
and $7,%eax
mov 0x1c0020(,%eax,4),%ecx
1:
add %ecx,movie_ms
call movie_advance
2:
popal
mov movie_ms,%eax
ret

movie_frame:
pushal
mov movie_ms,%eax
call trace_dword
mov $0x300000,%esi
mov $153600,%ecx
mov $0x811c9dc5,%ebx
1: lodsl
xor %eax,%ebx
imul $16777619,%ebx
dec %ecx
jnz 1b
mov %ebx,%eax
call trace_dword
popal
ret

play_movie:
fninit
setup_display
movl $(0x100020+movie_ticks-xm_base),0xac4658
movl $(0x100020+movie_peek-xm_base),0xac45fc
movl $(0x100020+movie_alloc-xm_base),0xac454c
movl $(0x100020+movie_free-xm_base),0xac4548
movl $0x4000000,movie_heap
movl $0x190104,0x4d7dc0
movl $display_first,0x4d7db0
movl $display_first,0x4d7dc8
movl $1,0x4d7db4
movb $'C',0x507360
movl $0,0x4b95fc
movl $0,0x4b9600
push $0x1f
push $0x7e0
push $0xf800
push $0x3f00000
mov $0x495d70,%eax
call *%eax
add $16,%esp
mov 0x4d8a24,%eax
movl $display_first,(%eax)
mov $0x478d30,%eax
call *%eax
mov $index,%esi
mov $48,%ecx
call trace_bytes
pushl side
pushl index
mov $0x40e480,%eax
call *%eax
add $8,%esp
call state
.irp field,movie_ms,polls,clock_reads,0x190304
mov \field,%eax
call trace_dword
.endr
mov $0x4df300,%esi
mov $40,%ecx
call trace_bytes
mov $0x4dda68,%esi
mov $40,%ecx
call trace_bytes
mov $0x300000,%esi
mov $614400,%ecx
call trace_bytes
jmp trace_finish

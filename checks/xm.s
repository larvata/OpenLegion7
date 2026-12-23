.code32
xm_base:
cli
cld
mov $0x3ff000,%esp
movl $0x100220,0x4d7c28
movl $0x100260,0x4d7c2c
movl $0x100280,0x4d7c30
movl $1,0x4c4620
mov $0x181000,%ebp
next:
cmpl $0,(%ebp)
je done
# Loader comparison uses a fresh zero-filled arena for each module.
# The long tracker comparisons deliberately reuse the previous heap.
cmpb $0,0x180004
jne 1f
call clear_arena
1:
movl $0x6000000,0x180000
mov $0x48944d,%eax
call *%eax
push $8
mov $0x489e82,%eax
call *%eax
add $4,%esp
mov %eax,0x4c462c
cmpb $2,0x180004
je soundtrack
push $2
push (%ebp)
mov $0x48ff5e,%eax
call *%eax
add $8,%esp
test %eax,%eax
jne fail
cmpb $0,0x180004
jne tracker
mov $0xe9,%dx
mov $0x5492ad,%esi
mov $20,%ecx
call trace_bytes
mov $0x5492cd,%esi
call trace_byte
mov $0x549319,%esi
mov $6,%ecx
call trace_bytes
mov $0x5492d7,%esi
call trace_byte
mov $0x548d7c,%esi
mov $256,%ecx
call trace_bytes
mov (%ebp),%eax
movzwl 70(%eax),%ebx
xor %edi,%edi
pattern:
mov 0x548e7c(,%edi,4),%esi
sub $4,%esi
mov (%esi),%ecx
add $4,%ecx
call trace_bytes
inc %edi
cmp %ebx,%edi
jb pattern
mov (%ebp),%eax
movzwl 72(%eax),%ebx
xor %edi,%edi
instrument:
cmp %ebx,%edi
jae start
mov 0x548b7c(,%edi,4),%esi
movzbl 0x85(%esi),%eax
mov $201,%ecx
call trace_bytes
test %eax,%eax
jnz sample
add $37,%esi
call trace_byte
jmp advance
sample:
test %eax,%eax
jz advance
mov $56,%ecx
call trace_bytes
push %esi
mov (%esi),%esi
test %esi,%esi
jz empty
sub $4,%esi
mov (%esi),%ecx
add $4,%ecx
call trace_bytes
empty:
pop %esi
add $8,%esi
dec %eax
jmp sample
advance:
inc %edi
jmp instrument
start:
push $0
mov $0x46f7f0,%eax
call *%eax
add $4,%esp
test %eax,%eax
jne fail
call channels
mov $0x46f800,%eax
call *%eax
call channels
add $4,%ebp
jmp next
channels:
mov $0xe9,%dx
mov $0x54931c,%esi
call trace_byte
mov $0x54777c,%esi
mov $64,%ecx
channel:
add $0x19,%esi
call trace_byte
add $0x20,%esi
call trace_byte
add $0x15,%esi
loop channel
ret
done:
cmpb $1,0x18003c
jne 1f
call multiplayer_names
1:
jmp trace_finish
fail:
mov $2,%al
out %al,$0xf4
hlt

.org 512
# Reserve space for the allocation length. All resizes here shrink.
push %edi
mov 0x180000,%edi
mov 8(%esp),%ecx
add $16,%edi
mov %ecx,-4(%edi)
lea 15(%edi,%ecx),%eax
and $-16,%eax
cmp $0x7f00000,%eax
ja fail
mov %eax,0x180000
push %edi
xor %eax,%eax
rep stosb
pop %eax
pop %edi
ret
.org 576
mov 4(%esp),%eax
mov 8(%esp),%ecx
cmp -4(%eax),%ecx
ja fail
mov %ecx,-4(%eax)
ret
.org 608
ret

.org 640
tracker:
# A signed left gain can address 128 rows before the scalar tables.
cmpb $3,0x180004
jne 2f
cmpl $0x181000,%ebp
jne 2f
mov $0xe9,%dx
mov $0x1e0000,%esi
mov $0x20000,%ecx
call trace_bytes
2:
# 0x4877e3 can read past an empty instrument. Record heap input before playback.
mov $0xe9,%dx
mov (%ebp),%eax
movzwl 72(%eax),%ecx
xor %edi,%edi
heap:
mov 0x548b7c(,%edi,4),%esi
cmpb $0,0x85(%esi)
jne 1f
add $238,%esi
call trace_byte
1:
inc %edi
loop heap
movl $0x200000,0x549350
movl $0x240000,0x549340
movl $0x250000,0x549338
cmpb $3,0x180004
setne 0x549366
movl $44100,0x549320
push $250
push $3
push $0
mov $0x4895a9,%eax
call *%eax
add $12,%esp
test %eax,%eax
jne fail
push $0
mov $0x46f7f0,%eax
call *%eax
add $4,%esp
movl $0,0x18000c
mov $1,%ebx
call render
movzwl 0x549326,%ebx
movzbl 0x54928b,%eax
imul %eax,%ebx
dec %ebx
call render
movl $1,0x18000c
movl $0,0x180010
long_run:
mov $16384,%ebx
call render
# Continue until the order counter moves backward, with at least 120 blocks.
movzbl 0x549288,%eax
cmp %al,0x180010
jbe 2f
movb $1,0x180011
2:
mov %al,0x180010
incl 0x18000c
cmpl $120,0x18000c
jbe long_run
cmpl $8192,0x18000c
ja fail
cmpb $0,0x54931c
je finished
cmpb $0,0x180011
je long_run
finished:
push $0
mov $0x46f800,%eax
call *%eax
add $4,%esp
mov $0x489623,%eax
call *%eax
add $4,%ebp
jmp next

render:
push %ebx
push $0x280000
mov $0x488e8f,%eax
call *%eax
add $8,%esp
mov $0xe9,%dx
mov %ebx,%eax
mov %eax,0x180008
mov $0x180008,%esi
mov $4,%ecx
call trace_bytes
mov $0x54931c,%esi
call trace_byte
mov $0x549284,%esi
mov $9,%ecx
call trace_bytes
mov $0x549324,%esi
mov $4,%ecx
call trace_bytes
mov $0x54932c,%esi
mov $4,%ecx
call trace_bytes
movzbl 0x549288,%eax
movzbl 0x548d7c(,%eax),%eax
mov 0x54927c,%ecx
sub 0x548e7c(,%eax,4),%ecx
mov %ecx,%eax
mov %eax,0x180008
mov $0x180008,%esi
mov $4,%ecx
call trace_bytes
cmpl $120,0x18000c
ja audio
mov $0x5479fc,%esi
movzbl 0x5492d7,%ecx
imul $80,%ecx
call trace_bytes
audio:
mov $0x280000,%esi
cmpl $0,0x18000c
jne checksum
lea (,%ebx,4),%ecx
call trace_bytes
ret
checksum:
mov %ebx,%ecx
mov $0x811c9dc5,%edi
1:
lodsl
xor %eax,%edi
imul $16777619,%edi
dec %ecx
jnz 1b
mov %edi,0x180008
mov $0x180008,%esi
mov $4,%ecx
call trace_bytes
ret

.org 1280
.ifdef MOVIE_AUDIO
jmp movie_file
.else
cmpb $0,0x180040
jne sample_open
mov 0x180020,%eax
mov %eax,0x180024
mov $0x180020,%eax
ret
.endif
.org 1312
.ifdef MOVIE_AUDIO
jmp movie_sleep
.endif
# Sleep: advance the scripted callbacks while the timer is active.
pushal
mov $0xe9,%dx
lea 36(%esp),%esi
mov $4,%ecx
call trace_bytes
cmpb $0,0x54931b
je 1f
mov $4,%ecx
cmpl $500,36(%esp)
je 2f
mov $8,%ecx
cmpl $1000,36(%esp)
je 2f
add 0x18002c,%ecx
2:
call callbacks
1:
popal
ret $4

soundtrack:
push %ebp
mov (%ebp),%eax
mov %eax,0x180020
mov %eax,0x180024
mov %esp,%ebp
push $1
movl $0,0x4aebe4
movl $0,0x4c4628
movw $1,0x4d85a0
movl $0x200000,0x549350
movl $0x240000,0x549340
movl $0x250000,0x549338
movl $0x270000,0x549348
movb $0xc3,0x270000
movl $0x280000,0x547760
movl $0x2c0000,0xa5746c
movl $0,0xac2930
movl $0,0x180018
movl $0,0x180028
.ifdef MOVIE_AUDIO
jmp play_movie
.endif
cmpb $1,0x18003c
je campaign
mov (%ebp),%eax
cmpl $-1,0x1000(%eax)
je menu
mov $0x40e62b,%eax
call *%eax
mov $0x40e691,%eax
call *%eax
# WS1 length in 100 ms steps. Count 125 ms callbacks through EOF.
mov (%ebp),%eax
mov 0x2000(%eax),%edx
mov %edx,0x180030
mov 0x1000(%eax),%eax
shl $2,%eax
xor %edx,%edx
mov $5,%ecx
div %ecx
mov %eax,%ecx
test %edx,%edx
setne 0x18002c
call callbacks
mov $0x40e7b3,%eax
call *%eax
call state
jmp audio_done
menu:
movl $0,0x180030
cmpl $0,0x180038
je stats
mov $1,%esi
mov $0x4512d6,%eax
call *%eax
call state
mov $4,%ecx
call callbacks
# Stop after the title teardown, before the Stats path.
movb $0xc3,0x451418
mov $0x4513c3,%eax
call *%eax
movb $0x68,0x451418
call state
mov 0x180038,%eax
mov %eax,0x180020
mov %eax,0x180024
movl $0,0x180018
movl $0,0x180028
stats:
mov $0x451418,%eax
call *%eax
mov 0x180034,%eax
mov %eax,0x180020
mov %eax,0x180024
movb $0x68,0x451439
mov $0x451439,%eax
call *%eax
mov $0x40d5cb,%eax
call *%eax
mov $1,%ecx
call callbacks
mov $0x40d5cb,%eax
call *%eax
mov $7,%ecx
call callbacks
# The two centered events bracket 0x40d3a0. Isolate the audio calls.
xor %esi,%esi
xor %ebx,%ebx
mov $0x40dba8,%eax
call *%eax
mov $4,%ecx
call callbacks
xor %esi,%esi
mov 0x4b95f4,%eax
mov $0x40dbed,%edx
call *%edx
mov $16,%ecx
call callbacks
# 0x46f5d0 running device changes at 0x40dfa7, 0x40dff7 and
# 0x40e175. The second change requests the dialog's 11000 Hz.
.macro change_device rate, mode
mov $0x40d5cb,%eax
call *%eax
movb $41,0x5492cf
movb $102,0x5492d2
push $\mode
push $\rate
mov $0x46f5d0,%eax
call *%eax
add $8,%esp
mov $0xe9,%dx
mov $0x5492cf,%esi
mov $6,%ecx
call trace_bytes
movl $0,0x180018
movl $0,0x180028
mov $8,%ecx
call callbacks
.endm
change_device 22050,3
change_device 11000,1
change_device 44000,3
change_device 44000,3
audio_done:
mov %ebp,%esp
pop %ebp
add $4,%ebp
jmp next

state:
mov $0xe9,%dx
mov $0x54931b,%esi
mov $2,%ecx
call trace_bytes
mov $0x4b95ec,%esi
mov $2,%ecx
call trace_bytes
mov $0x5492d7,%esi
call trace_byte
ret

.include "wave_callbacks.inc"

# Each independent campaign fixture gets a fresh startup RNG state,
# one installed mission number and its terrain word.
campaign:
mov (%ebp),%eax
mov (%eax),%eax
mov (%eax),%ecx
mov %ecx,0x4d97f0
mov 4(%eax),%ecx
mov %cx,0x8574f8
shr $16,%ecx
mov %cx,0x70db34
movw $1,0x803c40
mov $0x4513b6,%eax
call *%eax
# Give the original function its local filename buffer.
sub $0x200,%esp
movb $0xc3,0x4136db
mov $0x41361a,%eax
cmpl $0x181000,(%ebp)
jne 4f
call prepare_audio_display
mov $0x413554,%eax
4:
call *%eax
movb $0x8d,0x4136db
lea -0x170(%ebp),%esi
mov $0xe9,%dx
1:
lodsb
call trace_al
test %al,%al
jne 1b
# Resolve the original formatted sfx\bgm%d.xm name.
lea -0x170+7(%ebp),%esi
movzbl (%esi),%eax
sub $48,%eax
cmpb $46,1(%esi)
je 2f
imul $10,%eax
movzbl 1(%esi),%ecx
lea -48(%eax,%ecx),%eax
2:
cmp $18,%eax
ja fail
mov 0x184000(,%eax,4),%eax
test %eax,%eax
jz fail
mov %eax,0x180020
mov $0x4136db,%eax
call *%eax
cmpl $0x181000,(%ebp)
jne no_bank
movb $1,0x180040
movb $0x83,0x4136f3
movb $0x68,0x414cd7
movb $0xc3,0x414e7e
mov $0x4136f3,%eax
call *%eax
movb $0xc3,0x4136f3
movb $0xc3,0x414cd7
.ifdef GAMEPLAY_AUDIO
jmp gameplay
.endif
mov $0xe9,%dx
mov $0xaa2120,%esi
mov $256,%ecx
call trace_bytes
mov $0x7568d0,%esi
mov $16640,%ecx
call trace_bytes
mov $0x4f7358+1024,%esi
mov $256,%ecx
call trace_bytes
mov $0x4f7358+2048,%esi
mov $256,%ecx
call trace_bytes
mov $0x4f7358+3072,%esi
mov $256,%ecx
call trace_bytes
movl $1,0x4b5658
movb $0,0x180040
mov $0xe9,%dx
mov $0x716624,%esi
mov $2,%ecx
call trace_bytes
mov $0x4c4628,%esi
mov $4,%ecx
call trace_bytes
xor %ebx,%ebx
bank:
imul $40,%ebx,%esi
add $0x804720,%esi
1:
lodsb
call trace_al
test %al,%al
jne 1b
lea 0x719fd0(,%ebx,4),%esi
mov $4,%ecx
call trace_bytes
mov 0x859590(,%ebx,4),%eax
test %eax,%eax
setne %cl
cmp 0x5b6500(,%ebx,4),%eax
jne fail
mov %cl,%al
call trace_al
inc %ebx
cmp $78,%ebx
jb bank
jmp opened
no_bank:
mov $0x414c8b,%eax
call *%eax
opened:
mov $0xe9,%dx
mov $0x4b95f8,%esi
mov $4,%ecx
call trace_bytes
mov $0x4d97f0,%esi
mov $4,%ecx
call trace_bytes
call levels
call state
# Script zero through seven timer periods in the loading screen.
mov 0x4b95f8,%ecx
test %ecx,%ecx
jz launch
call callbacks
launch:
mov $0x41cf32,%eax
call *%eax
movl $0,0x180018
movl $0,0x180028
mov $0xe9,%dx
mov $0x549288,%esi
call trace_byte
call levels
call state
mov $8,%ecx
call callbacks
cmpl $0x181000,(%ebp)
jne cleanup
movw $40,0x7168ce
movw $30,0x71693e
mov $0x194000,%edi
event:
mov (%edi),%ebx
cmp $-1,%ebx
je countdown
mov $0xe9,%dx
mov %edi,%esi
mov $8,%ecx
call trace_bytes
movswl 6(%edi),%eax
push %eax
movswl 4(%edi),%eax
push %eax
pushl 0x719fd0(,%ebx,4)
pushl 0x859590(,%ebx,4)
mov $0x416e20,%eax
call *%eax
add $16,%esp
# Camera-relative dispatch may skip the call entirely at low levels.
mov $0xe9,%dx
mov 0x719fd0(,%ebx,4),%ecx
dec %ecx
imul $80,%ecx,%ecx
lea 0x547795(%ecx),%esi
call trace_byte
call trace_byte
lea 0x5477c8(%ecx),%esi
mov $4,%ecx
call trace_bytes
push %edi
mov $1,%ecx
call callbacks
pop %edi
add $8,%edi
jmp event
cleanup:
mov $0x4897c1,%eax
call *%eax
mov $0x486eda,%eax
call *%eax
mov $0x490c2b,%eax
call *%eax
jmp audio_done

levels:
mov $0x5492cf,%esi
mov $6,%ecx
call trace_bytes
ret

# Resolve the loose file passed to fopen against the installed SFX directory.
sample_open:
push %esi
push %edi
mov $0x1a0000,%eax
lookup:
cmpl $0,(%eax)
je fail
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
jne mismatch
inc %esi
inc %edi
test %cl,%cl
jnz 1b
mov (%eax),%ecx
mov %ecx,4(%eax)
pop %edi
pop %esi
ret
mismatch:
add $48,%eax
jmp lookup

# Object type 29, record 3. Call its update pointer with scripted tick deltas.
countdown:
mov $3,%ebx
movl $0,0x4b565c
movl $-1,0x9e3bd8
movl $-1,0x9e3bdc
movswl 0x4c1ad8,%eax
mov %eax,0x71b688+0xc30
movl $0x59fffff,0x71b610+0xc30
movl $0x4c00000,0x71b614+0xc30
movl $42,0x71b690+0xc30
movl $41,0x71b694+0xc30
movl $7,0x71b630+0xc30
movl $0,0x71b638+0xc30
movl $0,0x71b65c+0xc30
movw $76,0x6df0f8
call update_countdown
movw $1,0x6df0f8
call update_countdown
movw $80,0x6df0f8
call update_countdown
movl $0xc000000,0x71b610+0xc30
movl $-1,0x9e3bd8
movl $-1,0x9e3bdc
call update_countdown
movw $700,0x6df0f8
call update_countdown
movl $51,0x71b630+0xc30
call update_countdown
movl $-1,0x71b688+0xc30
movw $1,0x6df0f8
call update_countdown
# Expired type 29, no eligible targets. Slot 0 retains stale fields.
movl $2,0x71b600+0xc30
movw $3,0x804310
movl $0x55555555,%eax
mov $0x71b604,%edi
mov $259,%ecx
rep stosl
movl $1,0x805df0
movl $1,0x805df8
movw $1,0x6df150
movw $86,0x70d8b0
movw $48,0x70d980
movw $2,0x70da50
movw $2,0x6e5b40
movw $300,0x6e5a70
movl $300+320*65536,0x773450+2*(86*128+48)
movl $301+322*65536,0x773450+2*(87*128+48)
movl $51,0x71b630+0xc30
.rept 4
call phase_step
.endr
movl $0,0x9d6304
.rept 5
call phase_step
.endr
movl $70,0x71b630+0xc30
call phase_step
movw $0,0x6df3d4
movl $71,0x71b630+0xc30
call phase_step
mov $0x668cf0,%esi
mov $16384,%ecx
call trace_bytes
mov $0x70e620,%esi
mov $16384,%ecx
call trace_bytes
# Selector 1 at both ends of the song, an interior order and wrap.
movl $0xff002200,0x180044
mov 0x5492cd,%al
mov %al,0x180046
xor %esi,%esi
order_case:
mov $0,%edi
order_request:
mov 0x180044(%esi),%al
mov %al,0x549288
movb $0xff,0x549285
movb $0x5a,0x4c7c19
push %edi
push $1
mov $0x489696,%eax
call *%eax
add $8,%esp
mov $0xe9,%dx
call trace_al
mov 0x549288,%al
call trace_al
mov 0x549285,%al
call trace_al
mov 0x4c7c19,%al
call trace_al
inc %edi
cmp $256,%edi
jb order_request
inc %esi
cmp $4,%esi
jb order_case
jmp cleanup

phase_step:
call update_countdown
mov $0xe9,%dx
mov $0x71b600,%esi
mov $0x410,%ecx
call trace_bytes
mov $0x71b600+0xc30,%esi
mov $4,%ecx
call trace_bytes
mov $0x804310,%esi
call trace_byte
call trace_byte
mov $0x6df3d4,%esi
call trace_byte
call trace_byte
mov $0x9d6304,%esi
mov $4,%ecx
call trace_bytes
mov $0x773450+2*(86*128+48),%esi
mov $4,%ecx
call trace_bytes
mov $0x773450+2*(87*128+48),%esi
mov $4,%ecx
call trace_bytes
ret

update_countdown:
push %ebx
call *0x4c1ae4
add $4,%esp
mov $0xe9,%dx
mov $0x71b630+0xc30,%esi
mov $4,%ecx
call trace_bytes
mov $0x71b638+0xc30,%esi
mov $4,%ecx
call trace_bytes
mov $0x71b65c+0xc30,%esi
mov $4,%ecx
call trace_bytes
mov $0x71b688+0xc30,%esi
mov $16,%ecx
call trace_bytes
mov $0x9e3bd8,%esi
mov $8,%ecx
call trace_bytes
mov $0x4b565c,%esi
mov $4,%ecx
call trace_bytes
mov $0x549288,%esi
call trace_byte
mov $0x549285,%esi
call trace_byte
mov $0x4c7c19,%esi
call trace_byte
mov $0x5477c8+400,%esi
mov $4,%ecx
call trace_bytes
mov $0x5477c8+480,%esi
mov $4,%ecx
call trace_bytes
push %ebx
mov $1,%ecx
call callbacks
pop %ebx
ret

# Keep both back buffers clear of the audio workspace.
.set display_first,0x5000000
.ifdef MOVIE_AUDIO
.set display_second,display_first
.macro capture_primary
call movie_frame
.endm
.else
.set display_second,0x5100000
.macro capture_primary
.ifndef GAMEPLAY_AUDIO
.irp addr,0x90a278,0x4c4628
mov $\addr,%esi
mov $4,%ecx
call trace_bytes
.endr
.irp addr,0x507474,0x4b95ec
mov $\addr,%esi
mov $2,%ecx
call trace_bytes
.endr
mov $0x54931b,%esi
mov $2,%ecx
call trace_bytes
mov $0x300000,%esi
mov $614400,%ecx
call trace_bytes
.endif
.endm
.endif
.include "loading_display.inc"
prepare_audio_display:
setup_display
movl $0x1c0000,0x190034
movl $0x2200000,0x190038
movl $0x190000,0x4d8a24
movl $1,0x4d7db4
movl $0,0x4b5658
movl $65,0x90a278
movw $1,0x4d7df0
pushl 0x66cd44
mov $0x493b60,%eax
call *%eax
add $4,%esp
movw $1,0x507474
movw $0,0x4b95ec
movl $0x190104,0x4d7dc0
movl $display_first,0x4d7db0
movl $display_first,0x190000
mov $0xa55a,%eax
mov $display_first,%edi
mov $307200,%ecx
rep stosw
mov $0x1234,%eax
mov $display_second,%edi
mov $307200,%ecx
rep stosw
ret

# Isolate the filename calculation after 0x40c320. The timed-out
# result (-1) and every synchronized seven-bit value are inputs.
multiplayer_names:
push %ebp
mov %esp,%ebp
sub $0x200,%esp
movw $2,0x803c40
movb $0xc3,0x4136db
.irp terrain,0,3
movw $\terrain,0x70db34
mov $-1,%ebx
1:
mov %ebx,-0x20(%ebp)
mov $0x41366b,%eax
call *%eax
mov $0xe9,%dx
lea -0x20(%ebp),%esi
mov $4,%ecx
call trace_bytes
lea -0x170(%ebp),%esi
2:
lodsb
call trace_al
test %al,%al
jne 2b
inc %ebx
cmp $128,%ebx
jl 1b
.endr
leave
ret
clear_arena:
mov $0x6000000,%edi
mov 0x180000,%ecx
sub %edi,%ecx
jbe 1f
xor %eax,%eax
rep stosb
1:
ret
.include "trace_buffer.inc"

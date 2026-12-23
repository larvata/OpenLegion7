.code32
cli
cld
mov $0x3ff000,%esp
.macro dump addr,count
mov $\addr,%esi
mov $\count,%ecx
call trace_bytes
.endm
.macro fill addr,count,value=0
mov $\addr,%edi
mov $\count,%ecx
mov $\value,%al
rep stosb
.endm
.macro group addr,count
movw $4,\count
mov %dx,\addr
movw $3,\addr+2
mov %dx,\addr+4
movw $4,\addr+6
.endm
.set cell,50*128+40
movw $1,0x668ccc
movw $1,0x803c40
movw $2,0x834f88
movw $-1,0x83a402
movw $0,0x6e5a60
movw $0,0x507484
movw $0,0x4d85a0
movw $0,0x5474a8
movw $1,0x6df144
movl $4,0x719fd0+4*3
movw $40,0x7168ce
movw $30,0x71693e
movw $20,0x80315c
movw $15,0x7166a4
.irp n,1,2,3,4,5
movl $(60+\n),0x6dd210+4*\n
movl $(60-\n),0x6dd250+4*\n
.endr
dump 0x180000,4
next:
.irp addr,0x668cf0,0x70e620,0x8464f0,0x6d3920,0x83a4d0
fill \addr,16384
.endr
fill 0x8352f0,16384,1
fill 0x9014a0,32768,255
fill 0x773450,32768
fill 0x71b600,20*1040
fill 0x671a20,42*4
fill 0x773410,38
fill 0x6724b0,1280
fill 0x6df3e0,800
fill 0x719fb0,32
fill 0x9d6b70,32
fill 0x9d49a0,32
fill 0x6df1b0,500
movw $1,0x6df1b0+0x46
movw $1,0x6df1b0+0x56
.irp addr,0x9e3bd0,0x4af798,0x4af79c,0x9e2d80,0x773400,0x4af814
movl $0,\addr
.endr
.irp addr,0x4b5650,0x4b5bb0,0x4b5bb4
movl $-1,\addr
.endr
movw $0,0x66ccf0
movw $5,0x6e5b38
movw $-1,0x804310
movl $(0x5bdbf0+400),0x665680
mov 0x180004,%esi
push %esi
mov $(32+1744*6+96+600),%ecx
call trace_bytes
mov %esi,0x180004
pop %esi
mov %esi,%ebx
mov (%esi),%eax
mov %eax,0x4d97f0
and $1023,%eax
mov %eax,0x9d49c0
mov %eax,0x90a27c
movzwl 12(%esi),%eax
mov %eax,0x83e4d0
mov 14(%esi),%ax
mov %ax,0x5474a0
mov 16(%esi),%ax
mov %ax,0x4aee00
mov 20(%esi),%al
mov %al,0x8352f0+cell
mov 22(%esi),%ax
mov %ax,0x803c48
mov 24(%esi),%ax
mov %ax,0x773450+2*cell
movzwl 26(%esi),%eax
mov %eax,0x4b6528
movw $0,0x71667c
cmpw $3,4(%esi)
jne 1f
movw $1,0x71667c
1:
movzwl 6(%esi),%edx
mov %dx,0x6e75c0+0x2ef4
mov %dx,0x78bd70
group 0x6df160,0x6dd208
.irp n,0,3,11
group 0x66cdd0+80*\n,0x67fde0+2*\n
.endr
.irp n,1,7
group 0x77b4e0+80*\n,0x6dd2c0+2*\n
.endr
.irp n,0,8,33,95
group 0x6dd2f0+80*\n,0x6cc880+2*\n
.endr
.irp n,0,1,12654,16383
mov %dx,0x9014a0+2*\n
.endr
inc %edx
.irp n,0,1,-1,128,-128,256,-256,384,-384,512,640,1290
mov %dl,0x6d3920+cell+\n
mov %dl,0x83a4d0+cell+\n
.endr
movw $3,0x804702
movw $1,0x804704
movw $1,0x672d62
movw $0,0x672d64
movzwl 10(%esi),%eax
movw $2,0x6724b0+160(,%eax,2)
add $32,%esi
mov $0x67fe10,%edi
mov $(1744*6/4),%ecx
rep movsl
mov $0x5bbd40,%edi
mov $24,%ecx
rep movsl
mov $0x5bdbf0,%edi
mov $150,%ecx
rep movsl
cmpw $2,4(%ebx)
jne 2f
push $-1
push $1
movzwl 8(%ebx),%eax
push %eax
mov $0x4678d0,%eax
call *%eax
add $12,%esp
jmp 4f
2:
movzwl 6(%ebx),%edx
push %edx
mov $0x4210c0,%eax
cmpw $0,4(%ebx)
je 3f
mov $0x42d420,%eax
3:
call *%eax
add $4,%esp
4:
.irp addr,0x4d97f0,0x9d49c0,0x90a27c,0x9e3bd0,0x665680,0x773400,0x4b6528,0x4af798,0x4af79c,0x9e2d80
dump \addr,4
.endr
.irp addr,0x6e5b38,0x804310,0x66ccf0,0x78bd70,0x6dd208,0x6e75c0+0x2ef4
dump \addr,2
.endr
dump 0x671a20,42*4
dump 0x773410,38
dump 0x719fb0,32
dump 0x9d6b70,32
dump 0x9d49a0,32
dump 0x804700,16
dump 0x672d60,16
dump 0x6724b0,1280
dump 0x6df3e0,800
dump 0x6df160,80
dump 0x67fde0,24
dump 0x66cdd0,960
dump 0x6dd2c0,16
dump 0x77b4e0,640
dump 0x6cc880,192
dump 0x6dd2f0,7680
dump 0x5bbd40,96
dump 0x5bdbf0,600
dump 0x67fe10,1744*6
dump 0x71b600,20*1040
dump 0x9014a0,32768
dump 0x773450,32768
.irp addr,0x8464f0,0x6d3920,0x83a4d0,0x668cf0,0x70e620
dump \addr,16384
.endr
decl 0x180000
jnz next
jmp trace_finish
.include "trace_buffer.inc"

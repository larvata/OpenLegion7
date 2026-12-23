.code32
base:
cli
cld
mov $0x3ff000,%esp
movl $(0x100020+setup_directory-base),0xac4518
movl $(0x100020+setup_integer-base),0xac4484
movl $(0x100020+strings-base),0xac4520
.set placement_end,0x4040f8
movb $0xe9,placement_end
mov $(0x100020+placed-base),%eax
sub $(placement_end+5),%eax
mov %eax,placement_end+1
.set ai_end,0x404912
movb $0xe9,ai_end
mov $(0x100020+ai_placed-base),%eax
sub $(ai_end+5),%eax
mov %eax,ai_end+1
movb $0xc3,0x402e07
movb $0xc3,0x4169fe
mov $0x402390,%eax
call *%eax
mov 0x4b9608,%eax
call trace_dword
movl $0,0x175000
jmp mission
failed:
mov $2,%al
out %al,$0xf4
hlt
.include "table_files.inc"
.macro region address,size
mov $\address,%esi
mov $\size,%ecx
call trace_bytes
.endm
.macro fill address,size
mov $\address,%edi
mov $(\size/4),%ecx
rep stosl
.endm
.include "start_counts.inc"
.include "mission_layers.inc"
mission:
movl $0,0x92ab5c
prepare_layers
xor %eax,%eax
team_spans fill
.irp word,0x66ccf2,0x6df700,0x6df702,0x66cda4,0x66cda6,0x835150,0x66ccf4,0x6dd208,0x75ba10
movw $0,\word
.endr
movw $20,0x80315c
movw $15,0x7166a4
mov $0xa5a5a5a5,%eax
fill 0x67fe10,180*0x6d0
fill 0x5bdbf0,30000
fill 0x5bbd40,224
mov $0x67fe10,%edi
mov $180,%ecx
1:
movw $0,(%edi)
movw $0,0x65c(%edi)
movw $-1,0xd6(%edi)
movl $0,8(%edi)
add $0x6d0,%edi
loop 1b
xor %eax,%eax
fill 0x6d3920,16384
fill 0x804700,16
fill 0x672d60,16
fill 0x6724b0,1280
fill 0x6df3e0,800
fill 0x9d49a0,32
fill 0x7533e0,32
fill 0x805df0,800*224
fill 0x8464f0,16384
fill 0x78bdd0,16384
fill 0x853050,640
fill 0x85e7d0,16
fill 0x835040,20
fill 0x6df1b0,500
movw $0x55aa,0x6df206
movw $0,0x8349f0
fill 0x77b490,16
fill 0x8750d0,12
movw $0,0x8750dc
movw $0,0x4b5b78
movw $798,0x83a402
movl $1,0x6cc850
movl $0,0x5bcd74
mov $9999,%eax
fill 0x9098b0,800
mov $0xa5a5a5a5,%eax
fill 0x835260,32
movl $0,0x9d5ae4
movl $0,0x9d6b64
movw $1,0x803c40
movl $0,0x719fa4
movl $0,0x92ab5c
movw $0,0x6df144
movw $1,0x6df146
cmpl $30,0x175000
jb 2f
movw $3,0x803c40
mov 0x175000,%eax
sub $30,%eax
mov %eax,%ebx
and $3,%eax
mov %eax,0x9d5ae4
xor %edx,%edx
xchg %ebx,%eax
mov $3,%ecx
div %ecx
mov %edx,0x9d6b64
mov %ebx,%eax
add $3,%eax
mov %ax,0x834f88
cmpl $38,0x175000
jne 2f
movl $2,0x92ab5c
movw $6,0x834f88
2:
movw $1,0x668ccc
movw $3,0x507484
movw $-1,0x803c48
movl $1019,0x90a27c
movl $1,0x4d97f0
mov $0x467d80,%eax
call *%eax
mov 0x175000,%eax
xor %edx,%edx
mov $15,%ecx
div %ecx
cmp $2,%eax
jne 3f
mov $1,%eax
3:
mov %ax,0x5474b4
mov %ax,0x6df142
inc %edx
push %edx
mov $0x403350,%eax
call *%eax
add $4,%esp
call dump_units
region 0x835260,32
region 0x8046ec,2
region 0x507484,2
region 0x83e4d0,4
region 0x8046e8,4
region 0x8046f0,4
region 0x85e76c,4
region 0x67bd90,16384
region 0x84a500,32768
region 0x6df710,6000
region 0x6e5c50,6000
region 0x6e4e80,3000
region 0x754f74,2
region 0x70db80,160
region 0x83a350,160
region 0xa23500,4
team_results
mov 0x175000,%eax
mov 0x175200(,%eax,2),%ax
mov %ax,0x70db34
movw $123,0x668cce
movw $-1,0x835034
movw $7,0x66cd60
mov 0x175000,%eax
and $3,%eax
mov %ax,0x5474a0
mov $0x11223344,%eax
fill 0x6e0e80,16384
mov $0xa5a5a5a5,%eax
fill 0x85a760,16384
mov $0x3fe000,%ebp
mov $0x416910,%eax
call *%eax
mov $0xe9,%dx
region 0x70db34,2
region 0x7f7e30,16384
region 0x7fbe50,16384
region 0x668cce,2
region 0x66cd60,2
region 0x85a760,16384
incl 0x175000
cmpl $39,0x175000
jb mission
# Exercise mixed lists, invalid teams, special team 92 and the type-6 exclusion.
movw $1,0x803c40
movw $3,0x834f88
movl $3,0x5bcd74
movl $6,0x805df4
movl $2,0x805df4+224
movl $22,0x805df4+448
movw $43,0x67fe12+1744
mov $0x467d80,%eax
call *%eax
.macro link team,building,unit
push $\unit
push $\building
push $\team
mov $0x467bd0,%eax
call *%eax
add $12,%esp
mov $0xe9,%dx
region 0x665680,4
region 0x5bdbf0,600
region 0x5bbd40,224
region 0x8750d0,14
.endm
link 0,-1,0
link 4,-1,0
link 2,0,-1
link 2,1,-1
link 92,-1,1
link 2,2,-1
link 2,-1,1
link 3,1,-1
.include "unit_cases.inc"
.include "building_cases.inc"
.include "footprints.inc"
jmp trace_finish

placed:
call dump_units
mov 0x175000,%eax
cmp $30,%eax
jae dump_buildings
ai:
mov $0x404116,%edx
xor %eax,%eax
jmp *%edx
ai_placed:
call dump_units
dump_buildings:
region 0x805df0,800*224
region 0x773450,32768
region 0x8464f0,16384
region 0x78bdd0,16384
region 0x853050,640
region 0x85e7d0,16
region 0x77b490,16
region 0x5bdbf0,30000
region 0x8349f0,2
region 0x835040,20
lea 0x18(%esp),%esi
mov $4,%ecx
call trace_bytes
cmpl $30,0x175000
jae resume
lea 0x54(%esp),%esi
mov $4,%ecx
call trace_bytes
resume:
movswl 0x834f88,%eax
mov $0x404919,%edx
jmp *%edx
dump_units:
mov $0xe9,%dx
region 0x67fe10,180*0x6d0
region 0x6d3920,16384
region 0x8352f0,16384
region 0x804700,16
region 0x672d60,16
region 0x6724b0,1280
region 0x6df3e0,800
region 0x9d49a0,32
region 0x6e5b38,2
region 0x4b5650,4
region 0x4b5bb0,8
region 0x6ccad8,4
region 0x834a00,32
region 0x665680,4
region 0x5bdbf0,6400
region 0x5bbd40,224
region 0x8750d0,14
region 0x90a27c,4
region 0x4d97f0,4
ret
.include "setup_profile.inc"
.include "trace_buffer.inc"

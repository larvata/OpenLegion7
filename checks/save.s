.code32
loading_base:
cli
cld
mov $0x3ff000,%esp
call save_test
jmp trace_finish
.include "save_probe.inc"
.include "trace_buffer.inc"

# Large reference traces. probe.py supplies a write cursor and limit in
# reserved boot memory. A zero limit selects the original debugcon stream.
.set trace_cursor, 0x10fff0
.set trace_limit, 0x10fff4

# The caller supplies ESI, ECX exactly as for REP OUTSB.
trace_bytes:
    pushfl
    cmpl $0, trace_limit
    je 2f
    push %edi
    mov trace_cursor, %edi
    add %ecx, %edi
    jc trace_full
    cmp trace_limit, %edi
    ja trace_full
    mov %edi, trace_cursor
    sub %ecx, %edi
    rep movsb
    pop %edi
    popfl
    ret
2:  call trace_stdio
    popfl
    ret
trace_stdio:
    push %edx
    mov $0xe9, %dx
    rep outsb
    pop %edx
    ret
trace_full:
    mov $4, %al
    out %al, $0xf4
    hlt

# Single-byte equivalents of OUTSB and OUT AL. Preserve ECX and flags.
trace_byte:
    push %ecx
    mov $1, %ecx
    call trace_bytes
    pop %ecx
    ret
trace_al:
    push %esi
    push %eax
    mov %esp, %esi
    call trace_byte
    pop %eax
    pop %esi
    ret

# Record EAX in the same stream without disturbing any register.
trace_dword:
    push %esi
    push %ecx
    push %eax
    mov %esp, %esi
    mov $4, %ecx
    call trace_bytes
    pop %eax
    pop %ecx
    pop %esi
    ret

# In shared mode report the exclusive end through the QEMU debug port.
trace_finish:
    cmpl $0, trace_limit
    je 1f
    mov $trace_cursor, %esi
    mov $4, %ecx
    call trace_stdio
1:  mov $1, %al
    out %al, $0xf4
    hlt

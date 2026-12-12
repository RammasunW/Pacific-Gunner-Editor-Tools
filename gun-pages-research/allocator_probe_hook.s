.code32
.text
.globl _allocator_probe_hook
_allocator_probe_hook:
    /* At 0x4b6d5a: eax is the game object, ecx is the logical slot.
       Replace only its imul ecx,ecx,0x11c.  The next original instruction
       clears edx and defines flags, so flags from imul do not survive. */
    pushl %eax
    pushl %edx
    pushl %ecx
    pushl %eax
    call _allocator_probe_station_offset
    addl $8,%esp
    movl %eax,%ecx
    popl %edx
    popl %eax
    pushl $0x4b6d60
    ret

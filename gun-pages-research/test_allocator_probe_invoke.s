.code32
.text
.globl _test_allocator_probe
_test_allocator_probe:
    pushl %ebp
    movl %esp,%ebp
    movl 8(%ebp),%eax
    movl 12(%ebp),%ecx
    call _allocator_probe_hook
    popl %ebp
    ret

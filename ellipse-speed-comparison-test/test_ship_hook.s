.code32
.text
.globl _test_hook_invoke
_test_hook_invoke:
    pushl %ebp
    movl %esp,%ebp
    subl $0x30,%esp
    movl 8(%ebp),%eax
    addl $0x14,%eax
    movl %eax,-0x10(%ebp)
    movl 12(%ebp),%eax
    movl (%eax),%eax
    movl %eax,-0x20(%ebp)
    movl 16(%ebp),%eax
    movl (%eax),%eax
    movl %eax,-0x24(%ebp)
    call *20(%ebp)
    movl 12(%ebp),%eax
    movl -0x20(%ebp),%ecx
    movl %ecx,(%eax)
    movl 16(%ebp),%eax
    movl -0x24(%ebp),%ecx
    movl %ecx,(%eax)
    leave
    ret

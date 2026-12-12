.code32
.text
.globl _test_parse_hook, _test_bind_hook, _test_vector_hook, _test_finish_hook
_test_parse_hook:
    pushl %ebp
    movl %esp,%ebp
    subl $0x20,%esp
    leal -0x20(%ebp),%ecx
    movl 12(%ebp),%eax
    movl %eax,4(%ecx)
    movl 16(%ebp),%eax
    movl %eax,8(%ecx)
    pushl $0
    call *20(%ebp)
    leave
    ret
_test_bind_hook:
    pushl %ebp
    movl %esp,%ebp
    subl $0x120,%esp
    leal -0x120(%ebp),%eax
    movl %eax,-0x10(%ebp)
    movl 16(%ebp),%edx
    movl %edx,0x0c(%eax)
    movl 12(%ebp),%edx
    movl %edx,0x18(%eax)
    movl 8(%ebp),%eax
    movl %eax,-0x18(%ebp)
    movl %eax,-0x28(%ebp)
    movl %eax,-0x38(%ebp)
    pushl %eax
    call *20(%ebp)
    leave
    ret
_test_vector_hook:
    pushl %ebp
    movl %esp,%ebp
    subl $0x20,%esp
    movl 8(%ebp),%eax
    addl $0x14,%eax
    movl %eax,-0x10(%ebp)
    movl 12(%ebp),%edx
    movl (%edx),%ecx
    movl %ecx,0xf4(%eax)
    movl 4(%edx),%ecx
    movl %ecx,0xf8(%eax)
    movl 8(%edx),%ecx
    movl %ecx,0xfc(%eax)
    call *16(%ebp)
    movl -0x10(%ebp),%eax
    movl 12(%ebp),%edx
    movl 0xf4(%eax),%ecx
    movl %ecx,(%edx)
    movl 0xf8(%eax),%ecx
    movl %ecx,4(%edx)
    movl 0xfc(%eax),%ecx
    movl %ecx,8(%edx)
    leave
    ret
_test_finish_hook:
    pushl %ebp
    movl %esp,%ebp
    subl $0x120,%esp
    leal -0x120(%ebp),%eax
    movl %eax,-0x10(%ebp)
    movl 16(%ebp),%edx
    movl %edx,0x0c(%eax)
    movl 12(%ebp),%edx
    movl %edx,0x18(%eax)
    pushl $2
    movl 8(%ebp),%ecx
    call *20(%ebp)
    leave
    ret

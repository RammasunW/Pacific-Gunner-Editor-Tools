.code32
.text
.globl _test_digit_hook
_test_digit_hook:
    pushl %ebp
    movl %esp,%ebp
    pushl %ebx
    movl 8(%ebp),%eax
    movl %ebp,%ebx
    subl $0x60,%esp
    leal 0x50(%esp),%ebp
    movl %eax,-0x10(%ebp)
    call _gun_digit_hook
.globl _digit_test_resume
_digit_test_resume:
    movl -0x38(%ebp),%eax
    movl %ebx,%ebp
    leal -4(%ebp),%esp
    popl %ebx
    popl %ebp
    ret

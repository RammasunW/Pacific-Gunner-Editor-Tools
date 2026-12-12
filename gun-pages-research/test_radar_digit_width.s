.code32
.text
.globl _test_radar_digit_width
_test_radar_digit_width:
    pushl %ebp
    movl %esp,%ebp
    pushl %ebx
    movl 8(%ebp),%eax
    movl %ebp,%ebx
    subl $0x80,%esp
    leal 0x70(%esp),%ebp
    movl %eax,-0x6c(%ebp)
    call _radar_digit_width_hook
    popl %eax
    movl %ebx,%ebp
    leal -4(%ebp),%esp
    popl %ebx
    popl %ebp
    ret

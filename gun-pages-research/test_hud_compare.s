.code32
.text
.globl _test_hud_compare
_test_hud_compare:
    pushl %ebp
    movl %esp,%ebp
    pushl %ebx
    movl 8(%ebp),%eax
    movl 12(%ebp),%edx
    movl %ebp,%ebx
    subl $0x60,%esp
    leal 0x50(%esp),%ebp
    movl %eax,-0x50(%ebp)
    movl %edx,-0x34(%ebp)
    call _hud_selected_compare
    sete %al
    movzbl %al,%eax
    movl %ebx,%ebp
    leal -4(%ebp),%esp
    popl %ebx
    popl %ebp
    ret

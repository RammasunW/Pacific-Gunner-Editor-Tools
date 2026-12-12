.code32
.text
.globl _invoke_page_preview
_invoke_page_preview:
    pushl %ebp
    movl %esp,%ebp
    pushl %ebx
    subl $0x100,%esp
    movl %esp,%ebx
    /* Simulate the original font draw's eight 32-bit stack arguments. */
    subl $32,%esp
    call _page_preview_hook
    xorl %eax,%eax
    cmpl %ebx,%esp
    sete %al
    leal -4(%ebp),%esp
    popl %ebx
    popl %ebp
    ret

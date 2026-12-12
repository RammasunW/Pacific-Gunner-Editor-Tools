.code32
.text
.globl _radar_digit_width_hook
_radar_digit_width_hook:
    /* The original instruction pushes the font width. The call's return
     * address temporarily occupies that stack position, so swap it with the
     * chosen width and return without changing EAX or the caller's flags. */
    pushfl
    cmpl $10,-0x6c(%ebp)
    jae 1f
    popfl
    pushl %eax
    movl 4(%esp),%eax
    movl $0x3c9930be,4(%esp)
    xchgl %eax,(%esp)
    ret
1:  popfl
    pushl %eax
    movl 4(%esp),%eax
    movl $0x3c5c981c,4(%esp) /* 72% of the original width */
    xchgl %eax,(%esp)
    ret

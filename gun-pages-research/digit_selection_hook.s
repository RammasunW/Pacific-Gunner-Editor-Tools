.code32
.text
.globl _gun_digit_hook
_gun_digit_hook:
    pushfl
    pushal
    pushl -0x10(%ebp)
    call _gun_digit_hook_lookup
    addl $4,%esp
    movl %eax,-0x38(%ebp)
    popal
    popfl
    /* Resume after the original ten direct, fixed-record checks. */
.ifdef GUN_DIGIT_HOOK_TEST
    pushl $_digit_test_resume
.else
    pushl $0x4b2fb7
.endif
    ret

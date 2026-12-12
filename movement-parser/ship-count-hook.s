.code32
.section .text
.globl ship_count_hook
.globl ship_count_scan

# Called instead of the original aircraft-count accessor. ECX holds the
# entity manager; the current event is at [[ebp-0x10]+0x18]. The event parser
# already stores its category string at event+0x84.
ship_count_hook:
    pushl %ecx
    movl -0x10(%ebp),%eax
    movl 0x18(%eax),%ecx
    movl %ecx,0x6f6e0c  # diagnostics: current event pointer
    addl $0x84,%ecx
    pushl $0x6f6da0       # patched by builder to string in payload
    movl $0x4036cf,%eax
    call *%eax
    movl %eax,0x6f6e00  # diagnostics: category comparison result
    incl 0x6f6e04       # diagnostics: condition evaluations
    testl %eax,%eax
    popl %ecx
    je count_ships
    pushl $0x402496       # original plane-count accessor
    ret

count_ships:
ship_count_scan:
    pushl %ebx
    pushl %esi
    xorl %eax,%eax
    xorl %ebx,%ebx
    movl 0x4b4(%ecx),%esi
scan:
    cmpl %esi,%ebx
    jge done
    movl 4(%ecx,%ebx,4),%edx
    testl %edx,%edx
    jz next
    cmpw $0x0e,0x280(%edx)
    jne next
    cmpw $1,0x282(%edx)
    jne next
    incl %eax
next:
    incl %ebx
    jmp scan
done:
.ifndef SHIP_COUNT_TEST
    movl %eax,0x6f6e08  # diagnostics: most recent live ship count
.endif
    popl %esi
    popl %ebx
    ret

.globl ship_category
ship_category:
    .asciz "enemy_ship"

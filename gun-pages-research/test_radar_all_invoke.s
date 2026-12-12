.code32
.text
.macro INVOKE label, route, local, result
.globl \label
\label:
    pushl %ebp
    movl %esp,%ebp
    pushl %ebx
    movl 8(%ebp),%eax
    movl %ebp,%ebx
    subl $0x80,%esp
    leal 0x70(%esp),%ebp
    movl %eax,\local(%ebp)
    call \route
.ifnc \result,st
    movl %\result,%eax
.endif
    movl %ebx,%ebp
    leal -4(%ebp),%esp
    popl %ebx
    popl %ebp
    ret
.endm
INVOKE _test_radar_vector_edx, _radar_vector_edx, -0x14, edx
INVOKE _test_radar_vector_ecx, _radar_vector_ecx, -0x14, ecx
INVOKE _test_radar_vector_x, _radar_vector_x, -0x6c, st
INVOKE _test_radar_vector_z, _radar_vector_z, -0x6c, st

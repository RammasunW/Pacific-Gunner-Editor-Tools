.code32
.text
/* Replace a 7-byte LEA using the radar loop's logical station index. */
.macro VECTOR_ADDRESS label, saveoffset
.globl \label
\label:
    pushfl
    pushal
    pushl -0x14(%ebp)
    call _gun_radar_position
    addl $4,%esp
    movl %eax,\saveoffset(%esp)
    popal
    popfl
    ret
.endm
VECTOR_ADDRESS _radar_vector_edx, 20
VECTOR_ADDRESS _radar_vector_ecx, 24

/* The drawing loop loads X or Z onto the x87 stack. Preserve all general
 * registers and flags while leaving precisely one float on that stack. */
.macro VECTOR_FLOAT label, field
.globl \label
\label:
    pushfl
    pushal
    pushl -0x6c(%ebp)
    call _gun_radar_position
    addl $4,%esp
    flds \field(%eax)
    popal
    popfl
    ret
.endm
VECTOR_FLOAT _radar_vector_x, 0
VECTOR_FLOAT _radar_vector_z, 8

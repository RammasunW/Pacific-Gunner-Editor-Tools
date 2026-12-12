.code32
.global _radar_capture
_radar_capture:
    pushfl
    pushal
    mov 8(%ebp), %eax
    mov %eax, 0x794100
    mov -0x10(%ebp), %eax
    mov %eax, 0x794104
    incl 0x794108
    popal
    popfl
    mov 8(%ebp), %eax
    push %eax
    lea -0x58(%ebp), %ecx
    jmp 0x47a8f2
.org 0x100
.long 0, 0, 0

.code32
.global _entry
_entry:
 pushf
 push %eax
 mov -0x10(%ebp),%eax
 cmpw $12,0x280(%eax)
 jne 1f
 cmpl $0x6117c8,(%eax)
 jne 1f
 incl 0x78ab2c
1: pop %eax
 popf
 mov -0x10(%ebp),%ecx
 add $0x14,%ecx
 jmp 0x457a7f
.org 0x80
stage2:
 pushf
 push %eax
 mov -0x10(%ebp),%eax
 cmpw $12,0x280(%eax)
 jne 2f
 cmpl $0x6117c8,(%eax)
 jne 2f
 incl 0x78ab30
2: pop %eax
 popf
 fld -0x8c(%ebp)
 jmp 0x457ac2

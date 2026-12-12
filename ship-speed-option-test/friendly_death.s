.code32
.global _entry
_entry:
 je enemy_death
 mov -0x10(%ebp),%ecx
 cmpw $12,0x280(%ecx)
 jne other
 cmpl $0x6117c8,(%ecx)
 jne other
 push $0x611f7c
 add $0x370,%ecx
 call 0x4036cf
 test %eax,%eax
 jne other
 jmp 0x45a71b
enemy_death:
 jmp 0x4596b1
other:
 jmp 0x45a731

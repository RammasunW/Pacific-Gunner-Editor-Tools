.code32
.global _entry
_entry:
 mov -0x10(%ebp),%edx
 cmpw $12,0x280(%edx)
 jne original
 cmpl $0x6117c8,(%edx)
 jne original
 lea 0x370(%edx),%ecx
 push $0x611f7c
 call 0x4036cf
 test %eax,%eax
 jne original
 jmp 0x45787b
original:
 mov -0x10(%ebp),%edx
 cmpl $4,0x3858(%edx)
 jmp 0x4577a7

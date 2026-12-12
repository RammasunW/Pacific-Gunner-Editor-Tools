.code32
.global _entry
_entry:
 jne other
 jmp 0x4549a7
other:
 push $0x611f7c
 mov -0x10(%ebp),%ecx
 add $0x370,%ecx
 call 0x4036cf
 test %eax,%eax
 jne skip
 jmp 0x4549f1
skip:
 jmp 0x454cc3

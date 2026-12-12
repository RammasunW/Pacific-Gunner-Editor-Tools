.code32
.global _entry
_entry:
 cmp $13,%ecx
 je allow
 cmp $12,%ecx
 jne skip
 push %edx
 mov -0x10(%ebp),%edx
 cmpl $0x6117c8,(%edx)
 pop %edx
 jne skip
allow:
 jmp 0x4580a9
skip:
 jmp 0x458260

.code32
.global _entry
_entry:
# Called with flags from the enemy type comparison.
 jne check_friend
 jmp 0x461f1c
check_friend:
 cmp $12,%eax
 jne original_other
 mov -0x2ac(%ebp),%edx
 mov -0x10(%ebp),%ecx
 mov 4(%ecx,%edx,4),%ecx
 cmpl $0x6117c8,(%ecx)
 jne original_other
 push $0x611f7c
 add $0x370,%ecx
 call 0x4036cf
 test %eax,%eax
 je accept
original_other:
 jmp 0x461ec4
accept:
 jmp 0x461f1c

.code32
.global _entry
_entry:
 mov -0x10(%ebp),%ecx
 cmpw $13,0x280(%ecx)
 jne original
 cmpl $1,0x3858(%ecx)
 jne original
 mov -0x68(%ebp),%ecx
 cmpw $12,0x280(%ecx)
 jne original
 cmpw $1,0x282(%ecx)
 jne original
 cmpl $0x6117c8,(%ecx)
 jne original
 push $0x611f7c
 add $0x370,%ecx
 call 0x4036cf
 test %eax,%eax
 jne original
 jmp 0x457945
original:
 mov -0x68(%ebp),%ecx
 call 0x402a0e
 jmp 0x4578fd
.org 0x100
focus:
 mov -0x10(%ebp),%eax
 cmpw $13,0x280(%eax)
 jne focus_orig
 cmpl $1,0x3858(%eax)
 jne focus_orig
 mov -0x68(%ebp),%eax
 cmpw $12,0x280(%eax)
 jne focus_orig
 cmpw $1,0x282(%eax)
 jne focus_orig
 cmpl $0x6117c8,(%eax)
 jne focus_orig
 lea 0x370(%eax),%ecx
 push $0x611f7c
 call 0x4036cf
 test %eax,%eax
 jne focus_orig
 jmp 0x4578e5
focus_orig:
 mov -0x68(%ebp),%eax
 mov (%eax),%edx
 jmp 0x4578cd
.org 0x200
rock:
 pushf
 pusha
 mov -0x10(%ebp),%esi
 sub $0x14,%esi
 movzwl 0x280(%esi),%eax
 cmp $6,%eax
 je check_active
 cmp $14,%eax
 jne done
check_active:
 push %esi
 call 0x6afd05
 add $4,%esp
 test %eax,%eax
 jz done
 flds 0x29c(%esi)
 fsubs 0x2a8(%esi)
 fabs
 fcomps length_limit
 fnstsw %ax
 sahf
 jbe done
 flds -0x20(%ebp)
 fmuls scale
 fstps -0x20(%ebp)
 flds -0x24(%ebp)
 fmuls scale
 fstps -0x24(%ebp)
done:
 popa
 popf
 mov -0x10(%ebp),%ecx
 fld -0x20(%ebp)
 jmp 0x4ab118
.align 4
length_limit: .float 200.0
scale: .float 0.25

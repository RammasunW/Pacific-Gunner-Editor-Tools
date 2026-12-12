.code32
.global _entry
_entry:
 cmp $13,%eax
 je accept
 cmp $12,%eax
 jne other
 incl 0x78ab04
 mov -0x2ac(%ebp),%edx
 mov -0x10(%ebp),%ecx
 mov 4(%ecx,%edx,4),%ecx
 cmpl $0x6117c8,(%ecx)
 jne other
 push $0x611f7c
 add $0x370,%ecx
 call 0x4036cf
 test %eax,%eax
 je accept
other: jmp 0x461ec4
accept: jmp 0x461f1c
.org 0x100
kind:
 and $0xffff,%eax
 cmp $12,%eax
 jne kind_done
 push %ecx
 push %edx
 mov -0x2ac(%ebp),%edx
 mov -0x10(%ebp),%ecx
 mov 4(%ecx,%edx,4),%ecx
 cmpl $0x6117c8,(%ecx)
 jne kind_no
 push $0x611f7c
 add $0x370,%ecx
 call 0x4036cf
 test %eax,%eax
 jne kind_no
 incl 0x78ab08
 mov $16,%eax
 jmp kind_restore
kind_no: mov $12,%eax
kind_restore: pop %edx
 pop %ecx
kind_done: ret
.org 0x200
init:
 push $1
 sub $16,%esp
 mov %esp,%ecx
 mov %esp,-0x38(%ebp)
 lea -0x3c(%ebp),%eax
 push %eax
 push $0x403fc0
 call 0x402c25
 mov %eax,-0x1c0(%ebp)
 mov -0x1c0(%ebp),%ecx
 mov %ecx,-0x1c4(%ebp)
 movl $3,-4(%ebp)
 call 0x401a78
 mov %eax,%ecx
 movl $-1,-4(%ebp)
 call 0x40181b
 mov %eax,0x78ab00
 incl 0x78ab0c
 push $4
 push 0x78ab00
 call 0x401a78
 mov %eax,%ecx
 call 0x402e0f
 mov %eax,%ecx
 call 0x401370
 push $4
 push 0x78ab00
 call 0x401a78
 mov %eax,%ecx
 call 0x402e0f
 mov %eax,%ecx
 call 0x402563
 push $1
 sub $16,%esp
 jmp 0x478ab8
.org 0x300
render:
 cmpl $11,-0x128(%ebp)
 jne red
 incl 0x78ab10
 mov 0x78ab00,%edx
 jmp 0x47b5b1
red:
 mov 0x310(%ecx),%edx
 jmp 0x47b5b1
.org 0x3c0
.asciz "resource\\ui\\ui_blip_purple.tga"
.org 0x400
visibility:
 and $0xff,%eax
 test %eax,%eax
 jne visible
 mov -0x2ac(%ebp),%edx
 mov -0x10(%ebp),%ecx
 mov 4(%ecx,%edx,4),%ecx
 cmpl $0x6117c8,(%ecx)
 jne hidden
 cmpw $12,0x280(%ecx)
 jne hidden
 cmpw $1,0x282(%ecx)
 jne hidden
 push $0x611f7c
 add $0x370,%ecx
 call 0x4036cf
 test %eax,%eax
 jne hidden
visible: jmp 0x461d8c
hidden: jmp 0x4620a7

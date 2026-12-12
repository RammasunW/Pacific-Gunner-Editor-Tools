.code32
.global _entry
_entry:
 mov -0x10(%ebp),%ecx
 cmpw $12,0x280(%ecx)
 jne original
 cmpl $0x6117c8,(%ecx)
 jne original
 push $0x611f7c
 add $0x370,%ecx
 call 0x4036cf
 test %eax,%eax
 jne original
 incl 0x78ab14
 mov -0x68(%ebp),%ecx
 cmpw $1,0x282(%ecx)
 jne reject
 movzwl 0x280(%ecx),%eax
 mov %eax,0x78ab20
 mov -0x10(%ebp),%edx
 cmpl $2,0x3858(%edx)
 je torpedo_target
 cmpl $3,0x3858(%edx)
 je bomber_target
 cmp $5,%eax
 je accept
 cmp $13,%eax
 je accept
 cmp $14,%eax
 je accept
 cmp $15,%eax
 je accept
 jmp reject
torpedo_target:
 cmp $14,%eax
 je accept
 jmp reject
bomber_target:
 cmp $14,%eax
 je accept
 cmp $15,%eax
 je accept
reject:
 incl 0x78ab18
 jmp 0x458c7e
accept:
 mov %ecx,0x78ab24
 mov -0x10(%ebp),%edx
 mov %edx,0x78ab28
 incl 0x78ab1c
 jmp 0x457945
original:
 mov -0x68(%ebp),%ecx
 call 0x402a0e
 jmp 0x4578fd

.code32
.global _entry
_entry:
 push %ebx
 push %esi
 push %edi
 mov %ecx,%esi
 mov 16(%esp),%edi
 push %edi
 call 0x401a28
 test %al,%al
 jne collision_done
 mov %esi,%ebx
 mov %edi,%edx
 cmpw $12,0x280(%ebx)
 je check_plane
 mov %edi,%ebx
 mov %esi,%edx
 cmpw $12,0x280(%ebx)
 jne collision_done
check_plane:
 cmpl $0x6117c8,(%ebx)
 jne collision_done
 cmpw $1,0x282(%ebx)
 jne collision_done
 movzwl 0x280(%edx),%eax
 cmp $4,%eax
 je projectile_ok
 cmp $17,%eax
 jne return_false
projectile_ok:
 lea 0x370(%ebx),%ecx
 push $0x611f7c
 call 0x4036cf
 test %eax,%eax
 jne return_false
 incl 0x78b800
 mov $1,%eax
 jmp collision_done
return_false:
 xor %eax,%eax
collision_done:
 pop %edi
 pop %esi
 pop %ebx
 ret $4
.org 0x100
ship_target:
 mov -0x10(%ebp),%ecx
 cmpw $14,0x280(%ecx)
 jne old_fighter
 cmpl $4,0x3858(%ecx)
 jne old_fighter
 mov -0x68(%ebp),%ecx
 cmpw $12,0x280(%ecx)
 jne old_fighter
 cmpw $1,0x282(%ecx)
 jne old_fighter
 cmpl $0x6117c8,(%ecx)
 jne old_fighter
 push $0x611f7c
 add $0x370,%ecx
 call 0x4036cf
 test %eax,%eax
 jne old_fighter
 incl 0x78b804
 jmp 0x457945
old_fighter:
 mov -0x10(%ebp),%ecx
 cmpw $13,0x280(%ecx)
 jmp 0x78ac0b

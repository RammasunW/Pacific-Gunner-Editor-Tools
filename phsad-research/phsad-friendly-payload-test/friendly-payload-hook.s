.code32
.global _entry
_entry:
 push %ebx
 push %esi
 mov %ecx,%esi
 mov 12(%esp),%ebx
 push %ebx
 call 0x4036cf
 test %eax,%eax
 je done
 cmp $0x611538,%ebx
 je is_air
 cmp $0x611550,%ebx
 je is_water
 cmp $0x611528,%ebx
 je is_bomb
 jmp done
is_air: mov $friendly_air,%eax
 jmp compare
is_water: mov $friendly_water,%eax
 jmp compare
is_bomb: mov $friendly_bomb,%eax
compare:
 push %eax
 mov %esi,%ecx
 call 0x4036cf
done:
 pop %esi
 pop %ebx
 ret $4
.org 0x100
water_spawn:
 pushf
 push %eax
 push %ecx
 push %edx
 mov -0x10(%ebp),%ecx
 add $0x360,%ecx
 push $friendly_air
 call 0x4036cf
 test %eax,%eax
 je spawn_friend
 pop %edx
 pop %ecx
 pop %eax
 popf
 push $0x611550
 jmp 0x450f95
spawn_friend:
 pop %edx
 pop %ecx
 pop %eax
 popf
 push $friendly_water
 jmp 0x450f95
.org 0x1c0
friendly_air: .asciz "phsad_friend_air_torpedo"
friendly_water: .asciz "phsad_friend_water_torpedo"
friendly_bomb: .asciz "phsad_friend_bomb"

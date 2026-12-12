.code32
.text
.globl _hook_plane_bind, _hook_plane_finish, _hook_plane_transform
.globl _hook_plane_frame, _hook_plane_register, _hook_plane_collision, _hook_plane_reset
.globl _hook_plane_damage, _plane_impact_sound
.globl _hook_ship_rock
.globl _hook_speed_parse, _hook_speed_bind_plain, _hook_speed_bind_enemy
.globl _hook_speed_bind_gun, _hook_speed_scale

_hook_plane_bind:
    pushl 4(%esp)
    movl $0x4035f3,%eax
    call *%eax
    pushfl
    pushal
    movl -0x10(%ebp),%eax
    pushl 0x0c(%eax)
    pushl 0x18(%eax)
    pushl -0x50(%ebp)
    movl $0x6af9c2,%eax
    call *%eax
    addl $12,%esp
    popal
    popfl
    ret $4

_hook_plane_finish:
    pushfl
    pushal
    movl -0x10(%ebp),%eax
    pushl 0x0c(%eax)
    pushl 0x18(%eax)
    pushl 32(%esp)
    call _ship_speed_bind
    addl $12,%esp
    popal
    popfl
    pushfl
    pushal
    pushl 40(%esp)
    pushl 28(%esp)
    # After the first push, saved ECX moves from 24 to 28 bytes.
    call _plane_attach_finish
    addl $8,%esp
    testl %eax,%eax
    jz 1f
    popal
    popfl
    ret $4
1:  popal
    popfl
    pushl $0x6ae0ca
    ret

_hook_plane_transform:
    pushfl
    pushal
    pushl 0x699bc4
    pushl -0x10(%ebp)
    call _plane_attach_transform
    addl $8,%esp
    popal
    popfl
    movl -0x10(%ebp),%eax
    xorl %ecx,%ecx
    pushl $0x455c1f
    ret

_hook_plane_frame:
    call 0x6ae1a7
    pushfl
    pushal
    pushl 0x69a058
    call _ship_speed_prune
    addl $4,%esp
    pushl 0x699bc4
    pushl 0x69a058
    call _plane_attach_frame
    addl $8,%esp
    popal
    popfl
    ret

_hook_plane_register:
    pushfl
    pushal
    pushl 40(%esp)
    call _ship_speed_forget
    addl $4,%esp
    pushl 0x699bc4
    pushl 44(%esp)
    call _plane_attach_projectile
    addl $8,%esp
    popal
    popfl
    pushl $0x6ae25e
    ret

_hook_plane_collision:
    pushfl
    pushal
    movl 24(%esp),%eax
    movl 40(%esp),%edx
    pushl %edx
    pushl %eax
    call _plane_attach_ignore
    addl $8,%esp
    testl %eax,%eax
    jnz 2f
    popal
    popfl
    pushl $0x6ae000
    ret
2:  popal
    popfl
    ret $4

_hook_plane_reset:
    pushfl
    pushal
    call _plane_attach_reset
    call _ship_speed_reset
    popal
    popfl
    pushl $0x6ae249
    ret

# Reproduce the displaced x87 store first, then forward the hit only after
# the normal aircraft damage calculation has actually lowered health.
_hook_plane_damage:
    fstps 0x2c4(%eax)
    pushfl
    pushal
    pushl -0x08(%ebp)
    pushl -0x0c(%ebp)
    pushl 0x08(%ebp)
    pushl -0x04(%ebp)
    call _plane_attach_damage
    addl $16,%esp
    popal
    popfl
    pushl $0x45933c
    ret

# The same game audio entry point used by selectable-gun events. The stack
# argument is a game-owned C++ string constructed by the game's constructor;
# the audio method consumes and destroys it and returns with ret 0x18.
_plane_impact_sound:
    pushl %ebp
    movl %esp,%ebp
    subl $4,%esp
    movb $0,-4(%ebp)
    pushl $0
    pushl $0
    subl $16,%esp
    movl %esp,%ecx
    leal -4(%ebp),%eax
    pushl %eax
    pushl $_plane_impact_path
    movl $0x402c25,%eax
    call *%eax
    movl 8(%ebp),%ecx
    movl $0x401ed8,%eax
    call *%eax
    leave
    ret

_hook_ship_rock:
    pushfl
    pushal
    leal -0x24(%ebp),%eax
    pushl %eax
    leal -0x20(%ebp),%eax
    pushl %eax
    movl -0x10(%ebp),%eax
    subl $0x14,%eax
    pushl %eax
    call _ship_adjust_rock
    addl $12,%esp
    popal
    popfl
    movl -0x10(%ebp),%ecx
    flds -0x20(%ebp)
    pushl $0x4ab118
    ret

# Called only for add_entity and add_entity_gun parser append sites.
_hook_speed_parse:
    pushfl
    pushal
    movl 24(%esp),%eax
    pushl 8(%eax)
    pushl 4(%eax)
    pushl 8(%ebp)
    call _ship_speed_record
    addl $12,%esp
    popal
    popfl
    pushl $0x6ae1da
    ret

.macro speed_bind name, original, object
\name:
    pushl 4(%esp)
    movl $\original,%eax
    call *%eax
    pushfl
    pushal
    movl -0x10(%ebp),%eax
    pushl 0x0c(%eax)
    pushl 0x18(%eax)
    pushl \object(%ebp)
    call _ship_speed_bind
    addl $12,%esp
    popal
    popfl
    ret $4
.endm
speed_bind _hook_speed_bind_plain, 0x6ae28d, -0x18
speed_bind _hook_speed_bind_enemy, 0x6ae2d9, -0x28
speed_bind _hook_speed_bind_gun, 0x6ae2b3, -0x38

# The floating controller has finished choosing its movement vector; scale
# only horizontal components before the original position integration.
_hook_speed_scale:
    pushfl
    pushal
    movl -0x10(%ebp),%eax
    leal 0xf4(%eax),%edx
    pushl %edx
    subl $0x14,%eax
    pushl %eax
    call _ship_speed_scale
    addl $8,%esp
    popal
    popfl
    movl -0x10(%ebp),%eax
    addl $0xf4,%eax
    pushl $0x4ab4e5
    ret

.section .rdata
_plane_impact_path:
    .asciz "audio\\f_rico02.wav"

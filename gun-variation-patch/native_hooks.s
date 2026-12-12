.code32
.section .text
.globl _hook_event_append, _hook_reset, _hook_register, _hook_gun_override
.globl _hook_bind_plain, _hook_bind_gun, _hook_turn
.globl _hook_bind_enemy, _hook_turn_enemy
.globl _hook_threshold, _hook_camera, _hook_marker
.globl _hook_id_update, _hook_entity_condition
.globl _hook_conditional_plane
.globl _hook_conditional_plain, _hook_conditional_gun
.globl _hook_attach_spawn, _hook_attach_finish
.globl _hook_station_select
.globl _hook_radar_label
.globl _hook_station_transforms
.globl _hook_collision_owner

_hook_collision_owner:
    pushfl
    pushal
    movl 24(%esp),%eax
    movl 40(%esp),%edx
    pushl %edx
    pushl %eax
    call _native_ignore_collision
    addl $8,%esp
    testl %eax,%eax
    jnz skip_own_collision
    popal
    popfl
    pushl %ebp
    movl %esp,%ebp
    pushl $-1
    pushl $0x45f2a5
    ret
skip_own_collision:
    popal
    popfl
    ret $4

_hook_station_transforms:
    pushfl
    pushal
    movl $0x4085c0,%eax
    call *%eax
    pushl %eax
    movl -0x10(%ebp),%eax
    subl $0x14,%eax
    pushl %eax
    call _native_station_transforms
    addl $8,%esp
    popal
    popfl
    movl -0x10(%ebp),%ecx
    addl $0xac,%ecx
    pushl $0x4ab6ff
    ret

_hook_radar_label:
    pushfl
    pushal
    pushl -0x10(%ebp)
    leal -0x74(%ebp),%eax
    pushl %eax
    leal -0x70(%ebp),%eax
    pushl %eax
    pushl -0x6c(%ebp)
    call _native_radar_label
    addl $16,%esp
    popal
    popfl
    pushl $1
    movl 0x08(%ebp),%ecx
    pushl $0x47bc9f
    ret

_hook_station_select:
    pushfl
    pushal
    pushl 0x08(%ebp)
    call _native_stations_select
    addl $4,%esp
    popal
    popfl
    pushl $0x4a6a80
    ret

_hook_attach_spawn:
    pushfl
    pushal
    movl -0x10(%ebp),%eax
    pushl 0x0c(%eax)
    pushl 0x18(%eax)
    call _native_attachment_target
    addl $8,%esp
    testl %eax,%eax
    jz attach_ordinary
    cmpl $-1,%eax
    je attach_skip
    movl %eax,-0x38(%ebp)
    popal
    popfl
    pushl $0x47f829
    ret
attach_skip:
    popal
    popfl
    pushl $0x47f8f8
    ret
attach_ordinary:
    popal
    popfl
    pushl $0x384c
    pushl $0x47f682
    ret

_hook_attach_finish:
    pushfl
    pushal
    movl 40(%esp),%edx
    movl 24(%esp),%ecx
    movl -0x10(%ebp),%eax
    pushl 0x0c(%eax)
    pushl 0x18(%eax)
    pushl %edx
    pushl %ecx
    call _native_attachment_finish
    addl $16,%esp
    testl %eax,%eax
    jz station_normal
    popal
    popfl
    ret $4
station_normal:
    popal
    popfl
    movl $0x488a80,%eax
    jmp *%eax

.macro spawn_guard name, resume, setup
\name:
    pushfl
    pushal
    movl -0x10(%ebp),%eax
    pushl 0x69a058
    pushl 0x18(%eax)
    pushl %eax
    .if \setup == 1
    call _native_gun_spawn_allowed
    .else
    call _native_spawn_allowed
    .endif
    addl $12,%esp
    testl %eax,%eax
    jz skipped_\@
    popal
    popfl
    .if \setup == 0
    movl -0x10(%ebp),%edx
    movl 0x18(%edx),%eax
    .else
    movl -0x10(%ebp),%ecx
    movl 0x18(%ecx),%edx
    .endif
    pushl $\resume
    ret
skipped_\@:
    popal
    popfl
    movl -0x10(%ebp),%eax
    movl 0x18(%eax),%ecx
    movb $1,(%ecx)
    pushl $0x480819
    ret
.endm

spawn_guard _hook_conditional_plain, 0x47f2a0, 0
spawn_guard _hook_conditional_gun, 0x47f65c, 1

# Mark a rejected plane spawn complete and continue the event loop. The game
# must never re-evaluate it later and spawn it after the carrier is gone.
_hook_conditional_plane:
    pushfl
    pushal
    movl -0x10(%ebp),%eax
    pushl 0x69a058
    pushl 0x18(%eax)
    pushl %eax
    call _native_spawn_allowed
    addl $12,%esp
    testl %eax,%eax
    jz plane_skipped
    popal
    popfl
    movl -0x10(%ebp),%eax
    movl 0x18(%eax),%ecx
    pushl $0x47f903
    ret
plane_skipped:
    popal
    popfl
    movl -0x10(%ebp),%eax
    movl 0x18(%eax),%ecx
    movb $1,(%ecx)
    pushl $0x480819
    ret

# The game calls this once each active frame, immediately before updating and
# potentially removing entities. Observe tracked lifecycles first.
_hook_id_update:
    pushfl
    pushal
    pushl %ecx
    call _native_id_update
    addl $4,%esp
    movl $0x4085c0,%eax
    call *%eax
    pushl %eax
    call _native_stations_tick
    addl $4,%esp
    popal
    popfl
    pushl $0x40218f
    ret

# Replaces only the existing clear-entity count accessor; the game's original
# threshold comparison and wait machinery remain in charge.
_hook_entity_condition:
    movl -0x10(%ebp),%eax
    pushl 0x18(%eax)
    pushl %ecx
    call _native_condition_count
    addl $8,%esp
    ret

# Original event-vector thiscall; [ebp+8] is the parser cursor.
_hook_event_append:
    pushfl
    pushal
    cmpl $0x485738,36(%esp)
    jne no_gun_override_parse
    pushl 8(%ecx)
    pushl 4(%ecx)
    pushl 8(%ebp)
    call _native_record_gun_override
    addl $12,%esp
    movl 24(%esp),%ecx
no_gun_override_parse:
    pushl 8(%ecx)
    pushl 4(%ecx)
    pushl 8(%ebp)
    call _native_record
    addl $12,%esp
    movl %eax,8(%ebp)
    popal
    popfl
    pushl $0x4027f7
    ret

_hook_gun_override:
    pushfl
    pushal
    movl -0x10(%ebp),%edx
    pushl 0x0c(%edx)
    pushl 0x18(%edx)
    call _native_gun_override
    addl $8,%esp
    cmpl $-1,%eax
    je original_gun_type
    movl %eax,24(%esp)
    popal
    popfl
    pushl $0x47f8c3
    ret
original_gun_type:
    popal
    popfl
    movl 0xbc(%eax),%ecx
    pushl $0x47f8c3
    ret

_hook_reset:
    pushfl
    pushal
    call _native_reset
    popal
    popfl
    pushl %ebp
    movl %esp,%ebp
    subl $0x44,%esp
    pushl $0x4875b6
    ret

_hook_register:
    pushfl
    pushal
    pushl 40(%esp)
    call _native_forget
    addl $4,%esp
    movl 40(%esp),%eax
    pushl 0x699bc4
    pushl %eax
    call _native_projectile_record
    addl $8,%esp
    popal
    popfl
    pushl %ebp
    movl %esp,%ebp
    subl $0x50,%esp
    pushl $0x462546
    ret

_hook_bind_plain:
    pushl 4(%esp)
    movl $0x4035f3,%eax
    call *%eax
    pushfl
    pushal
    movl -0x10(%ebp),%eax
    pushl 0x0c(%eax)
    pushl 0x18(%eax)
    pushl -0x18(%ebp)
    call _native_bind
    addl $12,%esp
    popal
    popfl
    ret $4

_hook_bind_gun:
    pushl 4(%esp)
    movl $0x4035f3,%eax
    call *%eax
    pushfl
    pushal
    movl -0x10(%ebp),%eax
    pushl 0x0c(%eax)
    pushl 0x18(%eax)
    pushl -0x38(%ebp)
    call _native_bind_gun
    addl $12,%esp
    popal
    popfl
    ret $4

_hook_bind_enemy:
    pushl 4(%esp)
    movl $0x4035f3,%eax
    call *%eax
    pushfl
    pushal
    movl -0x10(%ebp),%eax
    pushl 0x0c(%eax)
    pushl 0x18(%eax)
    pushl -0x28(%ebp)
    call _native_bind
    addl $12,%esp
    popal
    popfl
    ret $4

# Preserve original landing-craft check; enable selected friendly objects too.
_hook_turn:
    testl %eax,%eax
    pushl $0x46474b
    jmp turn_selected
_hook_turn_enemy:
    testl %eax,%eax
    pushl $0x455ba2
turn_selected:
    pushfl
    pushal
    pushl -0x10(%ebp)
    call _native_active
    addl $4,%esp
    testl %eax,%eax
    jnz turn_apply
    popal
    popfl
    jne turn_unchanged
    movb $1,-0x14(%ebp)
turn_unchanged:
    ret
turn_apply:
    pushl -0x10(%ebp)
    call _native_is_ellipse
    addl $4,%esp
    testl %eax,%eax
    jz turn_rate_mode
    pushl -0x10(%ebp)
    call _native_ellipse_step
    addl $4,%esp
    movb $1,-0x14(%ebp)
    jmp turn_done
turn_rate_mode:
    pushl -0x10(%ebp)
    call _native_turn_rate
    addl $4,%esp
    fmull _rate_scale
    movl -0x10(%ebp),%eax
    cmpb $0,0x274(%eax)
    jne turn_timer
    movl $80,0x27c(%eax)
turn_timer:
    cmpl $20,0x27c(%eax)
    jge turn_timer_ready
    movl $20,0x27c(%eax)
turn_timer_ready:
    movl $80,%ecx
    subl 0x27c(%eax),%ecx
    pushl %ecx
    fildl (%esp)
    addl $4,%esp
    fmulp
    flds 0x108(%eax)
    fchs
    flds 0x110(%eax)
    fchs
    fpatan
    faddp
    fstps 0x278(%eax)
    movb $1,0x274(%eax)
    movb $1,-0x14(%ebp)
turn_done:
    popal
    popfl
    ret

# FPU ST(0) contains |yaw error|. Preserve the original comparison for all
# objects except selected ships, which use the smooth-turn zero threshold.
_hook_threshold:
    pushfl
    pushal
    movl -0x10(%ebp),%eax
    subl $0x14,%eax
    pushl %eax
    call _native_active
    addl $4,%esp
    testl %eax,%eax
    jnz threshold_selected
    popal
    popfl
    fcompl 0x619190
    ret
threshold_selected:
    popal
    popfl
    fcompl _zero
    ret

_hook_camera:
    pushl 4(%esp)
    movl $0x43b320,%eax
    call *%eax
    pushfl
    pushal
    movl 0x0c(%ebp),%eax
    cmpl $0,%eax
    jl camera_done
    cmpl $9,%eax
    jg camera_done
    movl -0x10(%ebp),%eax
    subl $0x14,%eax
    pushl %eax
    call _native_active
    addl $4,%esp
    testl %eax,%eax
    jz camera_done
    movl $0x4085c0,%eax
    call *%eax
    pushl -0x28(%ebp)
    pushl %eax
    movl -0x10(%ebp),%edx
    subl $0x14,%edx
    pushl %edx
    call _native_station_turn
    addl $12,%esp
    testl %eax,%eax
    jnz camera_done
    movl $0x4085c0,%eax
    call *%eax
    movl 0x0c(%ebp),%edx
    imull $0x11c,%edx,%edx
    flds -0x28(%ebp)
    fchs
    fadds 0x2c888(%eax,%edx)
    fstps 0x2c888(%eax,%edx)
    flds -0x28(%ebp)
    fchs
    fadds 0x2c8e0(%eax,%edx)
    fstps 0x2c8e0(%eax,%edx)
    flds -0x28(%ebp)
    fchs
    fadds 0x2c8e4(%eax,%edx)
    fstps 0x2c8e4(%eax,%edx)
camera_done:
    popal
    popfl
    ret $4

_hook_marker:
    je marker_update
    pushfl
    pushal
    movl -0x10(%ebp),%eax
    subl $0x14,%eax
    pushl %eax
    call _native_active
    addl $4,%esp
    testl %eax,%eax
    jz marker_skip
    popal
    popfl
marker_update:
    pushl $0x4ab620
    ret
marker_skip:
    popal
    popfl
    pushl $0x4ab6f6
    ret

.section .rdata
.align 8
_zero: .double 0.0
# Tentative conversion from degrees/second to a smoothly limited yaw target.
_rate_scale: .double 0.00025

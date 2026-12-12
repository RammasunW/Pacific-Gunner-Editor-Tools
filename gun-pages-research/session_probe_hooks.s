.code32
.text
.globl _gun_session_spawn_hook
_gun_session_spawn_hook:
    pushfl
    pushal
    pushl %ecx
    call _gun_session_before_spawn
    addl $4,%esp
    popal
    popfl
    /* Preserve the original thiscall and all already-pushed arguments. */
.ifdef GUN_SESSION_HOOK_TEST
    pushl $_test_allocator_target
.else
    pushl $0x402c2a
.endif
    ret

.globl _gun_session_player_update_hook
_gun_session_player_update_hook:
    pushfl
    pushal
    pushl %ecx
    call _gun_session_before_player_update
    addl $4,%esp
    popal
    popfl
    /* Reproduce the first five bytes of the player's update prologue. */
    pushl %ebp
    movl %esp,%ebp
    pushl $-1
.ifdef GUN_SESSION_HOOK_TEST
    pushl $_test_player_update_target
.else
    pushl $0x4b2555
.endif
    ret

.globl _gun_session_reset_hook
_gun_session_reset_hook:
    pushfl
    pushal
    call _gun_session_before_events_clear
    popal
    popfl
    /* This was already a jump to the plane/ship event-reset chain. Return
     * here after that chain finishes so old extra guns can be deactivated. */
    pushl $after_events_clear
.ifdef GUN_SESSION_HOOK_TEST
    pushl $_test_reset_target
.else
    pushl $0x78c0fd
.endif
    ret
after_events_clear:
    pushfl
    pushal
    call _gun_session_after_events_clear
    popal
    popfl
    ret

.globl _gun_session_player_clear_hook
_gun_session_player_clear_hook:
    /* Run the original thiscall first; records must remain bound through it. */
    pushl $after_player_clear
.ifdef GUN_SESSION_HOOK_TEST
    pushl $_test_player_clear_target
.else
    pushl $0x40179e
.endif
    ret
after_player_clear:
    pushfl
    pushal
    call _gun_session_after_player_clear
    popal
    popfl
    ret

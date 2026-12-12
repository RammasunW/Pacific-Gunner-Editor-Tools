.code32
.text
.globl _capture_hook
_capture_hook:
    pushfl
    pushl %eax
    movl 8(%ebp),%eax
    movl %eax,_radar_angle
    popl %eax
    popfl
    movl 8(%ebp),%eax
    pushl %eax
    leal -0x58(%ebp),%ecx
    pushl $0x47a8f2
    ret
.globl _draw_hook
_draw_hook:
    pushfl
    pushal
    pushl -0x10(%ebp)
.ifdef PG_HIGH_SIMULATION_RATE
    call _profile_terrain_draw
.else
    call _draw_terrain
.endif
    addl $4,%esp
    popal
    popfl
.ifdef PG_WIDE_HUD_CORNERS
    movl $1,_wide_hud_corner
.endif
    movl %esp,%esi
    movl 8(%ebp),%edx
    pushl $0x47b4c8
    ret

.ifdef PG_WIDE_HUD_CORNERS
.globl _wide_radar_end_hook
_wide_radar_end_hook:
    movl $0,_wide_hud_corner
    addl $0x1c0,%esp
    pushl $0x47be34
    ret
.endif

.ifdef PG_NATIVE_SCENE
.globl _native_menu_image_hook
_native_menu_image_hook:
    call _copy_native_menu_image@24
    cmpl %esp,%esi
    pushl $0x425b32
    ret
.endif

.ifdef PG_WIDE_PRESENTATION
.globl _wide_projection_hook
_wide_projection_hook:
    call _set_wide_projection@12
    cmpl %esp,%esi
    pushl $0x40eae5
    ret

.globl _wide_menu_mouse_hook
_wide_menu_mouse_hook:
    pushal
    pushl -4(%ebp)
    call _map_wide_menu_mouse
    addl $4,%esp
    popal
    movl -4(%ebp),%ecx
    cmpl $0,0x10(%ecx)
    pushl $0x449767
    ret
.endif

.ifdef PG_SCALED_CURSOR
.globl _background_input_error_hook
_background_input_error_hook:
    cmpl $0x80070005,-8(%ebp) /* DIERR_OTHERAPPHASPRIO */
    jne 1f
    pushal
    call _suppress_background_input_error
    testl %eax,%eax
    popal
    jnz 2f
1:
    movswl 0x65a16c,%eax
    pushl $0x42c908
    ret
2:
    pushl $0x42c948 /* Preserve the original failure return. */
    ret

.globl _script_sfx_playback_level_hook
_script_sfx_playback_level_hook:
    cmpl $0,_script_sfx_muted
    jne 1f
    flds 0x2f04(%eax)
    pushl $0x4a71f6
    ret
1:
    fldz
    pushl $0x4a71f6
    ret

.globl _script_sfx_apply_level_hook
_script_sfx_apply_level_hook:
    cmpl $0,_script_sfx_muted
    jne 1f
    movl 0x2f04(%edx),%eax
    pushl $0x49eaff
    ret
1:
    xorl %eax,%eax
    pushl $0x49eaff
    ret
.endif

.ifdef PG_HIGH_SIMULATION_RATE
.globl _torpedo_radar_palette_hook
_torpedo_radar_palette_hook:
    movl _torpedo_radar_palette,%eax
    pushl $0x47b71d
    ret

.globl _collision_range_hook
_collision_range_hook:
    pushfl
    pushal
    pushl 8(%ebp)
    pushl -0x10(%ebp)
    call _collision_pair_outside_range
    addl $8,%esp
    testl %eax,%eax
    jnz 1f
    popal
    popfl
    leal -0xac(%ebp),%eax
    pushl $0x45f338
    ret
1:
    popal
    popfl
    pushl $0x45fb74
    ret

.globl _fast_simulation_zoom_return_hook
_fast_simulation_zoom_return_hook:
    flds 0xc38c(%eax)
    fmuls _simulation_motion_scale
    faddp %st,%st(1)
    pushl $0x4b5424
    ret

.globl _fast_simulation_gravity_hook
_fast_simulation_gravity_hook:
    flds 0x100(%ecx)
    fmuls _simulation_motion_scale
    fchs
    faddp %st,%st(1)
    pushl $0x4aab9c
    ret

.globl _fast_simulation_spin_hook
_fast_simulation_spin_hook:
    flds 0xf0(%ecx)
    fmuls _simulation_motion_scale
    faddp %st,%st(1)
    pushl $0x4aaca4
    ret

.globl _fast_simulation_player_hook
_fast_simulation_player_hook:
    call _update_fast_simulation_player
    cmpl %esp,%esi
    pushl $0x4a1607
    ret

.globl _fast_simulation_air_path_hook
_fast_simulation_air_path_hook:
    flds 0x114(%eax)
    fmuls _simulation_motion_scale
    faddp %st,%st(1)
    pushl $0x4a896a
    ret

.globl _fast_simulation_ship_rock_phase_hook
_fast_simulation_ship_rock_phase_hook:
    fldl 0x611a00
    fmuls _simulation_motion_scale
    faddp %st,%st(1)
    pushl $0x4ab080
    ret

.globl _fast_simulation_air_turn_input_hook
_fast_simulation_air_turn_input_hook:
    fmuls _simulation_motion_scale
    fadds 0x228(%eax)
    pushl $0x4a9648
    ret

.globl _fast_simulation_air_turn_hook
_fast_simulation_air_turn_hook:
    fdivs 0x610d4c
    fmuls _simulation_motion_scale
    pushl $0x4a9706
    ret

.globl _fast_simulation_air_idle_turn_hook
_fast_simulation_air_idle_turn_hook:
    flds 0x228(%edx)
    fmuls _simulation_motion_scale
    faddp %st,%st(1)
    pushl $0x4a91e3
    ret

.macro air_turn_decay_hook name, coefficient, continuation
.globl \name
\name:
    fmull \coefficient
    pushl $\continuation
    ret
.endm

air_turn_decay_hook _fast_simulation_air_turn_decay_hook, _half_step_air_turn_decay, 0x4a971e
air_turn_decay_hook _fast_simulation_air_idle_decay_hook, _half_step_air_turn_decay, 0x4a91f8
air_turn_decay_hook _fast_simulation_air_idle_damping_hook, _half_step_air_idle_turn_decay, 0x4a91ce

.endif

.ifdef PG_HIGH_FRAME_RATE
.globl _high_rate_draw_hook
_high_rate_draw_hook:
    pushfl
    pushal
    movzbl -0x18(%ebp),%eax
    pushl %eax
    pushl -0x10(%ebp)
    call _run_frame_scheduler
    addl $8,%esp
    popal
    popfl
    ret
.endif

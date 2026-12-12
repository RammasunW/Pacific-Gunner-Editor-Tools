.code32
.text

/* Candidate replacements for the two HUD getter calls. Their thiscall
 * receiver remains in ECX, and the original getter pops its argument. The
 * getter's record access must also be routed before page one is enabled. */
.macro HUD_GETTER label, target
.globl \label
\label:
    pushl %eax
    movl _gun_hud_page,%eax
    leal (%eax,%eax,4),%eax
    leal (%eax,%eax),%eax
    addl %eax,8(%esp)
    popl %eax
    pushl $\target
    ret
.endm

.ifdef GUN_PAGE_ROUTE_TEST
HUD_GETTER _hud_activity_getter, _mock_activity_getter
HUD_GETTER _hud_ammo_getter, _mock_ammo_getter
.else
HUD_GETTER _hud_activity_getter, 0x402711
HUD_GETTER _hud_ammo_getter, 0x403a8f
.endif

/* Radar uses its own getters. Position has an output pointer as its first
 * stack argument; activity and ammo each have just the visible slot. */
.macro RADAR_GETTER label, target, argoffset
.globl \label
\label:
    pushl %eax
    movl _gun_hud_page,%eax
    leal (%eax,%eax,4),%eax
    leal (%eax,%eax),%eax
    addl %eax,\argoffset(%esp)
    popl %eax
    pushl $\target
    ret
.endm
.ifdef GUN_PAGE_ROUTE_TEST
RADAR_GETTER _radar_position_getter, _mock_position_getter, 12
RADAR_GETTER _radar_activity_getter, _mock_activity_getter, 8
RADAR_GETTER _radar_ammo_getter, _mock_ammo_getter, 8
.else
RADAR_GETTER _radar_position_getter, 0x4030a8, 12
RADAR_GETTER _radar_activity_getter, 0x402ac2, 8
RADAR_GETTER _radar_ammo_getter, 0x402086, 8
.endif

/* Replaces mov -0x50(%ebp),ecx; cmp -0x34(%ebp),ecx at 0x47b257.
 * The caller uses the flags for its following conditional jump. */
.globl _hud_selected_compare
_hud_selected_compare:
    pushl %eax
    movl _gun_hud_page,%eax
    leal (%eax,%eax,4),%eax
    leal (%eax,%eax),%eax
    movl -0x50(%ebp),%ecx
    leal (%ecx,%eax),%ecx
    popl %eax
    cmpl -0x34(%ebp),%ecx
    ret

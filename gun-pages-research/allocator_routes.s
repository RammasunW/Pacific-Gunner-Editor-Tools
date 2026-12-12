.code32
.text

/* Each 6-byte imul can eventually become a 5-byte call plus nop.  Preserve
 * registers and the flags produced by the original imul; only the original
 * destination register is replaced by the translated offset. */
.macro ROUTE label, reg, stride, function, saveoffset
.globl \label
\label:
    pushl %\reg
    imull $\stride,%\reg,%\reg
    pushfl
    pushal
    pushl 36(%esp)
    call \function
    addl $4,%esp
    movl %eax,\saveoffset(%esp)
    popal
    popfl
    leal 4(%esp),%esp
    ret
.endm

ROUTE _route_station_ecx, ecx, 0x11c, _allocator_route_station, 24
ROUTE _route_station_edx, edx, 0x11c, _allocator_route_station, 20
ROUTE _route_station_edi, edi, 0x11c, _allocator_route_station, 0
ROUTE _route_station_eax, eax, 0x11c, _allocator_route_station, 28
ROUTE _route_hud_station_edi, edi, 0x11c, _allocator_route_hud_station, 0
ROUTE _route_hud_station_ecx, ecx, 0x11c, _allocator_route_hud_station, 24
ROUTE _route_weapon_eax, eax, 0x117c, _allocator_route_weapon, 28
ROUTE _route_weapon_edx, edx, 0x117c, _allocator_route_weapon, 20
ROUTE _route_weapon_ecx, ecx, 0x117c, _allocator_route_weapon, 24
ROUTE _route_weapon_esi, esi, 0x117c, _allocator_route_weapon, 4

/* Plane health update multiplies EBX into EAX rather than in place. */
.globl _route_station_ebx_to_eax
_route_station_ebx_to_eax:
    pushl %ebx
    imull $0x11c,%ebx,%eax
    pushfl
    pushal
    pushl 36(%esp)
    call _allocator_route_station
    addl $4,%esp
    movl %eax,28(%esp)
    popal
    popfl
    leal 4(%esp),%esp
    ret

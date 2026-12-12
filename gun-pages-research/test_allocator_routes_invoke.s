.code32
.text
.macro WRAPPER label, route, reg
.globl \label
\label:
    movl 4(%esp),%\reg
    call \route
    movl %\reg,%eax
    ret
.endm
WRAPPER _test_station_ecx, _route_station_ecx, ecx
WRAPPER _test_station_edx, _route_station_edx, edx
WRAPPER _test_station_eax, _route_station_eax, eax
WRAPPER _test_hud_station_ecx, _route_hud_station_ecx, ecx
.globl _test_hud_station_edi
_test_hud_station_edi:
    pushl %edi
    movl 8(%esp),%edi
    call _route_hud_station_edi
    movl %edi,%eax
    popl %edi
    ret
.globl _test_station_edi
_test_station_edi:
    pushl %edi
    movl 8(%esp),%edi
    call _route_station_edi
    movl %edi,%eax
    popl %edi
    ret
WRAPPER _test_weapon_eax, _route_weapon_eax, eax
WRAPPER _test_weapon_edx, _route_weapon_edx, edx
WRAPPER _test_weapon_ecx, _route_weapon_ecx, ecx
.globl _test_station_ebx_to_eax
_test_station_ebx_to_eax:
    pushl %ebx
    movl 8(%esp),%ebx
    call _route_station_ebx_to_eax
    popl %ebx
    ret
.globl _test_weapon_esi
_test_weapon_esi:
    pushl %esi
    movl 8(%esp),%esi
    call _route_weapon_esi
    movl %esi,%eax
    popl %esi
    ret

.code32
.text
.global _capture_plane, _update_plane_gun, _after_entities
.global _track_projectile, _plane_collision

# This executable is for the single-plane test scenario.  The first friendly
# plane supplies the transform for station zero, which is an observer gun.
_capture_plane:
    pushl 4(%esp)
    movl $0x4035f3,%eax
    call *%eax
    pushfl
    pushal
    movl -0x50(%ebp),%ecx
    cmpw $12,0x280(%ecx)
    jne 1f
    cmpl $0x6117c8,(%ecx)
    jne 1f
    pushl $0x611f7c
    addl $0x370,%ecx
    movl $0x4036cf,%eax
    call *%eax
    testl %eax,%eax
    jne 1f
    movl -0x50(%ebp),%eax
    movl %eax,0x78b810
    # A new aircraft must never inherit shots from an earlier one.
    cld
    movl $0x78b820,%edi
    xorl %eax,%eax
    movl $300,%ecx
    rep stosl
1:  popal
    popfl
    ret $4

_update_plane_gun:
    pushfl
    pushal
    movl -0x10(%ebp),%ebx
    cmpl 0x78b810,%ebx
    jne 2f
    movl $0x4085c0,%eax
    call *%eax
    testl %eax,%eax
    jz 2f
    # Station origin is just above the aircraft origin.
    movl $0,0x2c890(%eax)
    movl $0x40000000,0x2c894(%eax)
    movl $0,0x2c898(%eax)
    leal 0xc4(%ebx),%edx
    pushl %edx
    pushl $0
    pushl %eax
    movl $0x6b0361,%eax
    call *%eax
    addl $12,%esp
2:  popal
    popfl
    movl -0x10(%ebp),%eax
    xorl %ecx,%ecx
    pushl $0x455c1f
    ret

# Once the plane is removed, remove its borrowed station with the game's
# regular station removal routine. Scan after the original entity update.
_after_entities:
    call 0x6ae1a7
    pushfl
    pushal
    movl 0x78b810,%edx
    testl %edx,%edx
    jz 5f
    movl 0x69a058,%ecx
    testl %ecx,%ecx
    jz 5f
    movl 0x4b4(%ecx),%eax
    cmpl $300,%eax
    ja 5f
    xorl %ebx,%ebx
3:  cmpl %eax,%ebx
    jae 4f
    cmpl %edx,4(%ecx,%ebx,4)
    je 6f
    incl %ebx
    jmp 3b
4:  movl $0,0x78b810
    movl $0x4085c0,%eax
    call *%eax
    testl %eax,%eax
    jz 5f
    movl %eax,%ecx
    pushl $0
    movl $0x4a5490,%eax
    call *%eax
    jmp 5f
    # Prune tags for projectiles which have left the entity pool. This keeps
    # a free slot for every possible live entity and prevents pointer reuse.
6:  # Like ship stations, expose the owner's current health to the game.
    # Do this after entity updates so the borrowed observer cannot overwrite it.
    pushl %eax
    pushl %ecx
    movl 0x699bc4,%ecx
    testl %ecx,%ecx
    jz 20f
    movl 0x2c4(%edx),%ebx
    movl %ebx,0x2c8f8(%ecx)
20: popl %ecx
    popl %eax
    xorl %esi,%esi
7:  movl 0x78b820(,%esi,4),%edx
    testl %edx,%edx
    jz 10f
    xorl %ebx,%ebx
8:  cmpl %eax,%ebx
    jae 9f
    cmpl %edx,4(%ecx,%ebx,4)
    je 10f
    incl %ebx
    jmp 8b
9:  movl $0,0x78b820(,%esi,4)
10: incl %esi
    cmpl $300,%esi
    jb 7b
5:  popal
    popfl
    ret

# The entity registration hook sees every new object. Forget any old record
# for its address first, then tag type-4 projectiles created from station 0.
_track_projectile:
    pushfl
    pushal
    movl 40(%esp),%edx
    xorl %esi,%esi
11: cmpl %edx,0x78b820(,%esi,4)
    jne 12f
    movl $0,0x78b820(,%esi,4)
12: incl %esi
    cmpl $300,%esi
    jb 11b
    cmpl $0,0x78b810
    je 15f
    cmpw $4,0x280(%edx)
    jne 15f
    movl 0x699bc4,%eax
    testl %eax,%eax
    jz 15f
    movl 0x1c8(%eax),%eax
    testl %eax,%eax
    jz 15f
    cmpl $0,0xb328(%eax)
    jne 15f
    xorl %esi,%esi
13: cmpl $0,0x78b820(,%esi,4)
    je 14f
    incl %esi
    cmpl $300,%esi
    jb 13b
    jmp 15f
14: movl %edx,0x78b820(,%esi,4)
15: popal
    popfl
    pushl $0x6ae25e
    ret

# Bypass only collisions between the tracked aircraft and its own shots.
# Other station shots and enemy projectiles retain the existing behavior.
_plane_collision:
    pushfl
    pushal
    movl 24(%esp),%eax
    movl 40(%esp),%edx
    movl 0x78b810,%ecx
    testl %ecx,%ecx
    jz 18f
    cmpl %ecx,%eax
    je 16f
    cmpl %ecx,%edx
    jne 18f
    movl %eax,%edx
16: xorl %esi,%esi
17: cmpl %edx,0x78b820(,%esi,4)
    je 19f
    incl %esi
    cmpl $300,%esi
    jb 17b
18: popal
    popfl
    pushl $0x6ae000
    ret
19: popal
    popfl
    ret $4

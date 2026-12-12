.code32
.text
.globl _page_preview_hook
_page_preview_hook:
    /* Forward the original arguments directly to the callee.  The game's
       font method removes its own 32 argument bytes, so an extra call frame
       here would make it consume the wrong stack slots. */
    popl page_return
    pushl $after_original_draw
.ifdef PG_NATIVE_HUD
    jmp _native_ammo_hud
.else
    pushl $0x4020ef
    ret
.endif
after_original_draw:
    pushfl
    pushal
.ifdef PG_NATIVE_HUD
.ifdef PG_WIDE_STATION_HUD
    cmpl $0,_wide_station_hud_active
    jne page_done
.endif
    call _draw_native_page_caption
    testl %eax,%eax
    jnz page_done
.endif
    /* Select the HUD font and a fixed green before drawing. The displaced
       ammo draw can leave the same font yellow or red at low ammunition. */
    pushl $0x3f000000  /* alpha = 0.5, matching the HUD */
    pushl $0           /* blue */
    pushl $0x3f800000  /* green */
    pushl $0           /* red */
    pushl $0x3d07fcb9  /* font height */
    pushl $0x3ccccccd  /* font width */
    subl $16,%esp
    movl %esp,%ecx
    leal -0x84(%ebp),%edx
    pushl %edx
    pushl $0x6130fc    /* "game_console" */
    movl $0x402c25,%eax
    call *%eax
    movl $0x40178a,%eax
    call *%eax
    movl %eax,%ecx
    movl $0x402f68,%eax
    call *%eax
    /* The existing HUD frame supplies the same font/render context as the
       displaced draw. The new caption is a visual placement experiment; it
       does not claim that a second page is functional. */
    pushl $1
    pushl 8(%ebp)
    pushl $0x3f75c28f  /* y = 0.96 */
    pushl $0x3dcccccd  /* x = 0.10, center of the score panel */
    subl $16,%esp
    movl %esp,%ecx
    leal -0x8c(%ebp),%edx
    pushl %edx
.ifdef GUN_DYNAMIC_PAGE
    movl $page_caption,%eax
    cmpl $1,_gun_hud_page
    jne 1f
    movl $page_caption_two,%eax
1:  pushl %eax
.else
    pushl $page_caption
.endif
    movl $0x402c25,%eax
    call *%eax
    movl $0x4019b5,%eax
    call *%eax
    movl %eax,%ecx
    movl $0x4020ef,%eax
    call *%eax
page_done:
    popal
    popfl
    jmp *page_return
.ifdef PG_NATIVE_HUD
/* The caller's frame holds the formatted number and the original BGR color. */
.macro HUD_NUMBER name, index
.globl \name
\name:
    pushfl
    pushal
.ifdef PG_WIDE_STATION_HUD
    cmpl $0,_wide_station_hud_active
    je 3f
    leal 56(%esp),%eax
    leal 60(%esp),%edx
    pushl %edx
    pushl %eax
    pushl $\index
    call _wide_station_label_position
    addl $12,%esp
    popal
    popfl
    pushl $0x4020ef
    ret
3:
.endif
    leal -0x4c(%ebp),%eax
    pushl %eax
    leal -0x30(%ebp),%eax
    pushl %eax
    pushl $\index
    call _draw_native_hud_number
    addl $12,%esp
    testl %eax,%eax
    jnz 1f
    popal
    popfl
    pushl $0x4020ef
    ret
1:
    popal
    popfl
    /* Match font routine cleanup for its by-value string and 32 argument bytes. */
    leal 4(%esp),%ecx
    movl $0x40338c,%eax
    call *%eax
    movb $1,%al
    ret $32
.endm
HUD_NUMBER _native_ammo_hud, 0
HUD_NUMBER _native_armor_hud, 1
HUD_NUMBER _native_score_hud, 2

.globl _native_gun_button_hook
_native_gun_button_hook:
    pushfl
    pushal
    pushl -0x5c(%ebp)
    pushl -0x50(%ebp)
    call _draw_native_gun_button
    addl $8,%esp
    testl %eax,%eax
    jnz 2f
    popal
    popfl
    movl -0x108(%ebp),%ecx
    call *0x1c(%edx)
    pushl $0x47b32d
    ret
2:
    popal
    popfl
    addl $4,%esp /* renderer argument normally removed by the sprite */
    pushl $0x47b32d
    ret
.endif

.ifdef PG_WIDE_STATION_HUD
.globl _wide_station_background_hook
_wide_station_background_hook:
    pushfl
    pushal
    movl -0x10(%ebp),%eax
    pushl (%eax)
    pushl 8(%ebp)
    call _draw_wide_station_hud
    addl $8,%esp
    testl %eax,%eax
    jnz 4f
    popal
    popfl
    movl -0xd0(%ebp),%ecx
    call *0x1c(%edx)
    pushl $0x47ad03
    ret
4:
    popal
    popfl
    addl $4,%esp
    pushl $0x47ad03
    ret

.globl _wide_station_bank_hook
_wide_station_bank_hook:
    cmpl $0,_wide_station_hud_active
    jne 5f
    movl $0,-0x50(%ebp)
    pushl $0x47b001
    ret
5:
    pushl $0x47b339
    ret

.globl _wide_station_icon_hook
_wide_station_icon_hook:
    movl $1,_wide_station_icon_drawing
    movl -0x110(%ebp),%ecx
    call *0x1c(%eax)
    movl $0,_wide_station_icon_drawing
    pushl $0x47b3e9
    ret
.endif
.data
.align 4
page_return:
    .long 0
.section .rdata,"dr"
page_caption:
    .asciz "PAGE 1/2"
.ifdef GUN_DYNAMIC_PAGE
page_caption_two:
    .asciz "PAGE 2/2"
.endif

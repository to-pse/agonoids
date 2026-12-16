; Copyright (C) 2026 Tobias Erichsen
; SPDX-License-Identifier: GPL-3.0-or-later
; Assemble the production routine verbatim, followed by the lab-only probe.
        .include "../src/hit_adl.asm"

; Standalone compiler proposal: signed 32-bit x / 256, result E:UHL.
; Little-endian ADL stack: return address, then x[0..3]. No frame needed.
        .globl _s32_adl
        .type _s32_adl,@function
_s32_adl:
        ld iy,0
        add iy,sp
        ld hl,(iy+4)       ; x[1..3] is the low 24 bits of floor(x/256)
        ld a,(iy+6)
        rlca
        sbc a,a            ; sign extension, Z iff x >= 0
        ld e,a
        ret z
        ld a,(iy+3)
        or a,a
        ret z              ; negative exact multiple
        ld bc,1
        add hl,bc          ; negative remainder: round toward zero
        ret nc
        inc e              ; -255..-1 maps to 0, not 0xff000000
        ret
        .size _s32_adl,.-_s32_adl

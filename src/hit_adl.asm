; Copyright (C) 2026 Tobias Erichsen
; SPDX-License-Identifier: GPL-3.0-or-later
; AgonDev C ABI (ADL), normalized Body positions only, 0 <= r <= 50.
; Drop the fraction of the absolute difference BEFORE toroidal folding.
; IX-6..-4 = Q8 scratch; IX-3 = zero padding; IX-2 = X in pixels.
        .assume adl=1
        .section .text
        .globl _hit_adl
        .type _hit_adl,@function

        .macro axis offset,span
        ld iy,(ix+6)
        ld hl,(iy+\offset)
        ld iy,(ix+9)
        ld bc,(iy+\offset)
        or a,a
        sbc hl,bc
        jr nc,.Lpositive\@
        ex de,hl
        or a,a
        sbc hl,hl
        sbc hl,de
.Lpositive\@:
        ld (ix-6),hl
        ld hl,(ix-5)       ; bytes 1,2,zero: logical >> 8
        ld bc,(ix+12)
        or a,a
        sbc hl,bc
        jr c,.Lnear\@
        jr z,.Lnear\@
        ; direct distance > r. Test span - distance <= r.
        add hl,bc
        ex de,hl
        ld hl,\span
        or a,a
        sbc hl,de
        or a,a
        sbc hl,bc
        jr c,.Lnear\@
        jp nz,.Lmiss
.Lnear\@:
        add hl,bc          ; HL = accepted distance, BC = r
        .endm

_hit_adl:
        push ix
        ld ix,0
        add ix,sp
        ld hl,0
        push hl
        push hl
        axis 0,640
        ld (ix-2),l
        axis 4,480
        ld h,l
        mlt hl             ; y*y
        ld de,0
        ld e,(ix-2)
        ld d,e
        mlt de             ; x*x
        add hl,de
        ex de,hl
        ld b,c
        mlt bc             ; r*r
        ld hl,0
        add hl,bc
        or a,a
        sbc hl,de
        sbc hl,hl
        inc hl             ; borrow -> 0, otherwise 1
        jr .Ldone
.Lmiss:
        ld hl,0
.Ldone:
        ld sp,ix
        pop ix
        ret
        .size _hit_adl,.-_hit_adl

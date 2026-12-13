; Copyright (C) 2026 Tobias Erichsen
; SPDX-License-Identifier: GPL-3.0-or-later
        .assume adl=1
        .section .text
        .global _probe
        .extern __setflag
_probe:
        push ix
        push iy
        push bc
        push de
        ld ix,0
        add ix,sp
        ld a,(ix+15)
        ld l,a
        ld h,0x5a
        push hl
        pop af
        ld hl,0x123456
        ld bc,0x234567
        ld de,0x345678
        ld ix,0x456789
        ld iy,0x56789a
        call __setflag
        ld (_observed+0),hl
        ld (_observed+3),bc
        ld (_observed+6),de
        ld (_observed+9),ix
        ld (_observed+12),iy
        push af
        pop hl
        ld (_observed+15),hl
        pop de
        pop bc
        pop iy
        pop ix
        ret
        .extern _observed

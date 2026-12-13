; Copyright (C) 2026 Tobias Erichsen
; SPDX-License-Identifier: GPL-3.0-or-later
; eZ80 ADL compiler ABI: correct S for signed comparison (S XOR P/V).
; Preserve A, all other flags, and all general registers.
        .assume adl=1
        .section .text
        .global __setflag
__setflag:
        ret po
        push hl
        push af
        pop hl
        ld a,l
        xor a,80h
        ld l,a
        push hl
        pop af
        pop hl
        ret

; Plan L6 lc-rom-write-ram: write RAM under read-ROM, execute ROM at the same
; address, switch to RAM and execute RAM there (the DOS 3.3 / pinball pattern).
; $FF58 is RTS in the Apple II+ ROM. Expected: X = 0 under ROM, X = $42 under RAM.
        org     $300
        lda     $c081           ; read ROM, write RAM (two odd accesses)
        lda     $c081
        lda     #$a2            ; RAM copy at $FF58: LDX #$42 ; RTS
        sta     $ff58
        lda     #$42
        sta     $ff59
        lda     #$60
        sta     $ff5a
        ldx     #0
        jsr     $ff58           ; executes ROM: RTS, X unchanged
        stx     $0200
        lda     $c080           ; read RAM, write protected
        ldx     #0
        jsr     $ff58           ; executes RAM: X = $42
        stx     $0201
        jmp     $0380

        org     $0380
stop:   jmp     stop

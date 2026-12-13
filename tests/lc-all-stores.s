; Plan T1: code runs from bank 1, bank 2 and HIGH RAM in one recording. The
; HIGH unit must plan one view per representative, not one per bank view.
        org     $300
        lda     $c08b           ; bank 1, RAM read, write enabled
        lda     $c08b
        lda     #$a2            ; D000 (bank 1): LDX #$11 ; RTS
        sta     $d000
        lda     #$11
        sta     $d001
        lda     #$60
        sta     $d002
        lda     #$a0            ; E000: LDY #$33 ; RTS
        sta     $e000
        lda     #$33
        sta     $e001
        lda     #$60
        sta     $e002
        lda     $c083           ; bank 2, RAM read, write enabled
        lda     $c083
        lda     #$a2            ; D000 (bank 2): LDX #$22 ; RTS
        sta     $d000
        lda     #$22
        sta     $d001
        lda     #$60
        sta     $d002
        jsr     $d000
        stx     $0200           ; $22
        jsr     $e000
        sty     $0201           ; $33
        lda     $c08b           ; bank 1 read
        jsr     $d000
        stx     $0202           ; $11
        jsr     $e000
        sty     $0203           ; $33
        jmp     $0380

        org     $0380
stop:   jmp     stop

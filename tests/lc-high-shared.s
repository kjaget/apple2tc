; Plan L6 lc-high-shared: HIGH code (E100) called with bank 1 and with bank 2
; selected. HIGH RAM is shared, so X counts 1 then 2.
        org     $300
        lda     $c081           ; read ROM, write RAM, bank 2
        lda     $c081
        lda     #$e8            ; INX
        sta     $e100
        lda     #$60            ; RTS
        sta     $e101
        ldx     #0
        lda     $c088           ; bank 1, read RAM, write protected
        jsr     $e100
        stx     $0200
        lda     $c080           ; bank 2, read RAM, write protected
        jsr     $e100
        stx     $0201
        jmp     $0380

        org     $0380
stop:   jmp     stop

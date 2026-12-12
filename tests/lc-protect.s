; Plan L6 lc-protect: writes while write-protected leave the code unchanged.
; Expected: the routine at $D000 (bank 2) still loads $11.
        org     $300
        lda     $c081           ; write enabled, bank 2
        lda     $c081
        lda     #$a9            ; LDA #$11 ; RTS at $D000
        sta     $d000
        lda     #$11
        sta     $d001
        lda     #$60
        sta     $d002
        lda     $c080           ; read RAM bank 2, write protected
        lda     #$ea
        sta     $d000           ; ignored
        sta     $d001           ; ignored
        jsr     $d000
        sta     $0200           ; A = $11
        jmp     $0380

        org     $0380
stop:   jmp     stop

; Plan L6 lc-selfmod: a local variant inside HIGH. The LDA immediate at $E300
; changes between two calls (EOS $EF46 analogue).
        org     $300
        lda     $c083           ; RAM read, write enabled, bank 2
        lda     $c083
        lda     #$a9            ; E300: LDA #$11 ; E302: RTS
        sta     $e300
        lda     #$11
        sta     $e301
        lda     #$60
        sta     $e302
        jsr     $e300
        sta     $0200           ; A = $11
        lda     #$22
        sta     $e301           ; operand variant
        jsr     $e300
        sta     $0201           ; A = $22
        jmp     $0380

        org     $0380
stop:   jmp     stop

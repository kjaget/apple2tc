; Regression fixture for regions plan D8: a --from-rom boot whose program
; calls ROM routines. Run it with CALL 768 from BASIC; the routine at $0300
; is the only RAM code, and the ROM entries it reaches must all be supported.
        org     $300
        lda     #$41
        jsr     $fded           ; COUT: ROM at $F800-$FFFF
        lda     #$8d
        jsr     $fded
        rts

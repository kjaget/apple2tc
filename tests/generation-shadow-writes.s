        org     $300
        ldx     #$ff
        txs
        jsr     $0340
        jsr     $0350
        jsr     $0360
        jsr     $0370
        jmp     $0380

        org     $340
        rts

        org     $350
        inc     $0340
        rts

        org     $360
        lda     #$40
        sta     $10
        lda     #$03
        sta     $11
        ldy     #$00
        lda     #$60
        sta     ($10),y
        rts

        org     $370
        ldx     #$01
        lda     #$61
        sta     $033f,x
        rts

        org     $380
        jmp     $0380

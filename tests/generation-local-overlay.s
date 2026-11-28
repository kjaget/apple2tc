        org     $300
        lda     #$00
        sta     $0202
        lda     #$a2
        sta     $0400
        lda     #$a0
        sta     $0405
        jsr     overlay
        lda     #$a9
        sta     $0405
        jsr     unaffected
        lda     #$a9
        sta     $0400
        jsr     overlay
        jmp     done

        org     $380
done:   jmp     done

        org     $400
overlay:
        lda     #$11
        sta     $0200
        lda     #$22
        sta     $0201
        rts

        org     $900
unaffected:
        inc     $0202
        rts

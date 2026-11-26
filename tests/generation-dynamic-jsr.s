        org     $300
        lda     #$00
        sta     $0331
        lda     #$05
        sta     $0332
        jsr     $0330
        lda     #$5a
        sta     $0200
        jmp     done

        org     $330
dynamic:
        jsr     $0400
        rts

        org     $380
done:
        jmp     done

        org     $400
old_target:
        rts

        org     $500
new_target:
        inc     $0201
        rts

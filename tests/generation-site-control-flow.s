        org     $300
        ldx     #$00
        lda     #$44
        jsr     routine
        jmp     done

        org     $380
done:   jmp     done

        org     $400
routine:
        sta     $0200,x
        lda     #$11
        sta     $0201
        rts

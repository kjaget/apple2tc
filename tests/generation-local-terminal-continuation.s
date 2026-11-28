        org     $300
        ldx     #$00
        lda     #$60
        sta     $0210
        jsr     routine
        lda     #$9d
        sta     $0210
        jsr     routine
        jmp     done

        org     $320
routine:
        lda     $0210
        sta     target
target: sta     $0200,x
        lda     #$11
        sta     $0201
        rts

        org     $380
done:   jmp     done

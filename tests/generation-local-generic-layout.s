        org     $300
        ldx     #$9d
        lda     #$a9
        sta     target
        lda     #$11
        sta     target+1
        jsr     routine
        sta     $0200
        lda     #$4c
        sta     target
        lda     #$50
        sta     target+1
        lda     #$03
        sta     target+2
        jsr     routine
        sta     $0201
        jmp     done

        org     $340
routine:
target: lda     #$22
        rts

        org     $350
        rts

        org     $380
done:   jmp     done

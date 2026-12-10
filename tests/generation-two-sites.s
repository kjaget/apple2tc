        org     $300
        jsr     routine
        lda     #$a2
        sta     s1
        jsr     routine
        lda     #$a2
        sta     s2
        jsr     routine
        jmp     done

        org     $380
done:   jmp     done

        org     $400
routine:
s1:     lda     #$11
        sta     $0200
s2:     lda     #$22
        sta     $0201
        rts

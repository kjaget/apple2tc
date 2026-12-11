        org     $300
wait:   lda     $c000
        bpl     wait
        sta     $c010
        cmp     #$c1
        beq     first
        cmp     #$c2
        bne     wait
        lda     #$10
        bne     target
first:  lda     #$20
target: sta     $0700
        lda     #$07
        sta     $0701
        jmp     ($0700)

        org     $710
        lda     #$77
        sta     $0201
        rts

        org     $720
        lda     #$88
        sta     $0201
        rts

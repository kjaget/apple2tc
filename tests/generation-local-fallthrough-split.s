        org     $300
start:  lda     $c000
        bpl     start
        sta     $c010
        cmp     #$c1
        beq     selectLong
        cmp     #$c2
        bne     start
        lda     #$20
        sta     $30
        lda     #$04
        sta     $31
        jmp     ($30)
selectLong:
        lda     #$00
        sta     $30
        lda     #$04
        sta     $31
        jmp     ($30)

        org     $340
target: sta     $0200
suffix: sta     $0201
        rts

        org     $380
done:   jmp     done

        org     $400
longLayout:
        ldx     #$9d
        lda     #$22
        jsr     target
        lda     #$60
        sta     $0340
        jsr     target
        jmp     done

        org     $420
splitLayout:
        ldx     #$9d
        lda     #$8d
        sta     $0340
        lda     #$60
        sta     $0343
        lda     #$33
        jsr     target
        lda     #$43
        sta     $30
        lda     #$03
        sta     $31
        jsr     indirectEntry
        jmp     done

        org     $460
indirectEntry:
        jmp     ($30)

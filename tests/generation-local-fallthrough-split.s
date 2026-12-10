        org     $300
start:  lda     $c000
        bpl     start
        sta     $c010
        cmp     #$c1
        beq     selectLong
        cmp     #$c2
        beq     selectSplit
        cmp     #$c3
        bne     start
        jmp     chainLayout
selectSplit:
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

        org     $480
chainLayout:
        lda     #$44
        jsr     chainStart
        lda     #$60
        sta     $0350
        lda     #$33
        sta     $0356
        jsr     chainStart
        lda     #$8d
        sta     $0350
        lda     #$60
        sta     $0353
        lda     #$55
        jsr     chainStart
        lda     #$8d
        sta     $0353
        lda     #$60
        sta     $0356
        lda     #$66
        jsr     chainStart
        lda     #$53
        sta     $32
        lda     #$03
        sta     $33
        jsr     chainIndirectEntry
        lda     #$56
        sta     $32
        lda     #$03
        sta     $33
        jsr     chainIndirectEntry
        jmp     done

        org     $350
chainStart:
        sta     $0202
chainMiddle:
        sta     $0203
chainSuffix:
        sta     $0204
        rts

        org     $460
indirectEntry:
        jmp     ($30)

        org     $4d0
chainIndirectEntry:
        jmp     ($32)

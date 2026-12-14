; A common block falls straight into a replacement region's entry. The block at
; $5FF8 ends at $5FFF, so its fall-through is $6000, the first entry of the
; relocated region (copied from $4000 as in generation-region-relocate.s). The
; split rule (remaining-work plan A6) ends the common block at that entry instead
; of reporting "block crosses replacement region boundary".
        org     $300
        cld
        ldy     #$00
copy:   lda     $4000,y
        sta     $6000,y
        iny
        cpy     #$40
        bne     copy
        jsr     fall
        jsr     $6000
        lda     #$ea
        sta     $0500
        jmp     done

        org     $380
done:   jmp     done

; Common code that falls into the region entry at $6000.
        org     $5ff8
fall:   lda     #$01
        sta     $0200
        nop
        nop
        nop

; Source image of the relocated region. The first routine spans $6000-$6013 and
; jumps to $6030; the second routine sits at $6020.
        org     $4000
        lda     #$11
        sta     $0201
        lda     #$12
        sta     $0202
        lda     #$13
        sta     $0203
        lda     #$14
        sta     $0204
        lda     #$15
        sta     $0205
        jmp     $6030
        org     $4020
        lda     #$55
        sta     $0206
        rts
        org     $4030
        lda     #$66
        sta     $0207
        rts

; The mapped bytes at the destination differ from the relocated code.
        org     $6000
        ds      $40,$ea

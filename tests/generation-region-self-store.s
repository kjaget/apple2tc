; A routine inside the region stores a byte over itself (same value). The
; store hits the region's signature, so the generated version function
; re-checks the signature before the next block. The store also splits the
; recording into generations, so the rest of the routine is recorded later.
        org     $300
        cld
        ldy     #$00
copy:   lda     $4000,y
        sta     $6000,y
        iny
        cpy     #$18
        bne     copy
        jsr     $6000
        jmp     done

        org     $380
done:   jmp     done

        org     $4000
        lda     $6000
        sta     $6000
        lda     #$11
        sta     $0200
        lda     #$12
        sta     $0201
        lda     #$13
        sta     $0202
        rts

        org     $6000
        ds      $18,$ea

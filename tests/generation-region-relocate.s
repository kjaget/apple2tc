; A relocation: 64 bytes are copied from $4000 to $6000 over different mapped
; bytes. The first routine runs, a generation boundary is forced, then a second
; routine inside the relocated area runs for the first time (its bytes are
; recorded later than the install).
        org     $300
        cld
        ldy     #$00
copy:   lda     $4000,y
        sta     $6000,y
        iny
        cpy     #$40
        bne     copy
        jsr     $6000
        lda     #$60
        sta     $0500
        jsr     $0500
        lda     #$ea
        sta     $0500
        jsr     $6020
        lda     #$60
        sta     $0500
        jsr     $0500
        lda     #$ea
        sta     $0500
        jmp     done

        org     $380
done:   jmp     done

; Source image of the relocated code. The first routine spans $6000-$6013 and
; jumps to $6030; the second routine sits at $6020.
        org     $4000
        lda     #$11
        sta     $0200
        lda     #$12
        sta     $0201
        lda     #$13
        sta     $0202
        lda     #$14
        sta     $0203
        lda     #$15
        sta     $0204
        jmp     $6030
        org     $4020
        lda     #$55
        sta     $0205
        rts
        org     $4030
        lda     #$66
        sta     $0206
        rts
        org     $4040

; The mapped bytes at the destination differ from the relocated code.
        org     $6000
        ds      $40,$ea

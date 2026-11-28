        org     $300
        lda     #$55
        sta     $02ff
        ldx     #$00
        jsr     routine
        ldx     #$01
        jsr     routine
        jmp     done

        org     $320
routine:
        lda     #$a0
        sta     target
target: lda     #$11
        lda     $02ff,x
        sta     $0220,x
        cpx     #$01
        bne     taken
        lda     #$77
        sta     $0201
        jmp     exit
taken:  lda     #$33
        sta     $0200
exit:   rts

        org     $380
done:   jmp     done

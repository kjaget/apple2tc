        org     $300
        jsr     value
        sta     $200
        lda     #$66
        sta     value+1
        jsr     value
        sta     $201
        jmp     done

        org     $380
done:   jmp     done

        org     $600
value:  lda     #$55
        rts

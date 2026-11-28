        org     $300
        ldx     #$00
        jsr     routine
        ldx     #$20
        jsr     routine
        jmp     done

        org     $320
routine:
        lda     #$a2
        sta     target,x
target: lda     #$11
        sta     $0200
        rts

        org     $380
done:   jmp     done

        org     $300
wait:   lda     $c000
        bpl     wait
        sta     $c010
        cmp     #$c1
        beq     first
        cmp     #$c2
        bne     wait
        lda     #$a2
        sta     $600
        jsr     $600
        stx     $200
        jmp     done
first:  jsr     $600
        sta     $200
        jmp     done

        org     $380
done:   jmp     done

        org     $600
        lda     #$55
        ldy     #$55
        rts

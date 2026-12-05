        org     $300
wait:   lda     $c000
        bpl     wait
        sta     $c010
        cmp     #$c1
        beq     first
        cmp     #$c2
        bne     wait
        lda     #$05
        bne     select
first:  lda     #$04
select: sta     $11
        lda     #$00
        sta     $10
        jmp     ($10)

        org     $380
done:   jmp     done

        org     $400
        lda     #$11
        sta     $0200
        jmp     done

        org     $500
        lda     #$22
        sta     $0200
        jmp     done

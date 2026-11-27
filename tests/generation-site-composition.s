        org     $300
        jsr     code_sites
        jmp     done

        org     $380
done:   jmp     done

        org     $400
code_sites:
        lda     #$11
        sta     $0200
        lda     #$22
        sta     $0201
        rts

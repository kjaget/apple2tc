        org     $300
        lda     #$a2
        sta     site
        jsr     routine
        lda     #$a9
        sta     site
        jsr     routine
        jmp     done

        org     $380
done:   jmp     done

        org     $400
routine: lda    #$00
site:   lda     #$11
        sta     $0200
        rts

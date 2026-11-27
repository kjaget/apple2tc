        org     $300
        lda     #$01
        beq     writer
        jsr     $0340
loop:   jmp     loop
writer: sta     $0341
        jmp     loop

        org     $340
        lda     #$60
        rts

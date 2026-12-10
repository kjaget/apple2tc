        org     $300
        lda     #$01
        beq     writer
        jsr     $0340
        jmp     done
loop:   jmp     loop
writer: sta     $0341
        jmp     done

        org     $340
        lda     #$60
        rts

        org     $380
done:   jmp     done

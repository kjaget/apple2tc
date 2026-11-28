        org     $300
        lda     #$42
        sta     $0201
        lda     #$a2
        sta     $030a
target: lda     #$11
        sta     $0200
        jmp     done

        org     $380
done:   jmp     done

        org     $300
        lda     #$00
        sta     $0311
        lda     #$05
        sta     $0312
        jmp     $0310

        org     $310
dynamic:
        jmp     $0400

        org     $400
old_target:
        jmp     old_target

        org     $380
done:   jmp     done

        org     $500
new_target:
        lda     #$5a
        sta     $0200
        jmp     done

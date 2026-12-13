; A JSR whose fall-through is its own target: with routine extraction the entry
; leaves the function, and the call block that stands in for it must not keep the
; entry alive as a second block at the same address ("Duplicated BB address").
        org     $300
        jsr     sub
sub:    lda     #$01
        sta     $0200
        rts
        org     $380
done:   jmp     done

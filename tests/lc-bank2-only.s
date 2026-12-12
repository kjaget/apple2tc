; Plan L6 fail-closed fixture: only bank 2 is ever executed in upper memory, so
; the recording has no BANK1 store. The fail-closed driver switches to bank 1
; and runs upper code, which must fail with "Unrecorded language-card mapping".
        org     $300
        lda     $c083           ; RAM read, write enabled, bank 2
        lda     $c083
        lda     #$a9            ; D000: LDA #$5A ; RTS (bank 2)
        sta     $d000
        lda     #$5a
        sta     $d001
        lda     #$60
        sta     $d002
        jsr     $d000
        sta     $0200           ; A = $5A
        jmp     $0380

        org     $0380
stop:   jmp     stop

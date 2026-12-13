; Fail-closed fixture for IR-C: the language-card switch is chosen by a data
; byte, so a driver can change the mapping before the program runs. Recorded
; with $0210 = 3 ($C083: RAM read, write enabled, bank 2). The driver pokes 8
; ($C08B: bank 1, never recorded) or 2 ($C082: ROM read, where nothing was
; recorded at $D000) and the call to $D000 must stop with a reason.
        org     $300
        ldx     $0390
        lda     $c080,x
        lda     $c080,x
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

        org     $0390
mode:   ds      1,$03

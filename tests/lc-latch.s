; Plan L6 lc-latch: the switch latch. $C081 then $C083 (different odd
; addresses) enable writes. A routine in HIGH RAM at $E500 (called with RAM read
; selected) uses an odd switch, which changes the latch from upper-memory code.
        org     $300
        lda     $c081           ; odd: latch set, ROM read
        lda     $c083           ; odd again: writes enabled, RAM2 selected
        lda     #$a9            ; D000: LDA #$5A ; RTS
        sta     $d000
        lda     #$5a
        sta     $d001
        lda     #$60
        sta     $d002
        lda     $c080           ; read RAM bank 2, write protected
        jsr     $d000
        sta     $0200           ; A = $5A
        lda     $c081           ; ROM read, writes enabled again
        lda     $c081
        lda     #$ad            ; E500: LDA $C083 ; LDA #$77 ; RTS
        sta     $e500
        lda     #$83
        sta     $e501
        lda     #$c0
        sta     $e502
        lda     #$a9
        sta     $e503
        lda     #$77
        sta     $e504
        lda     #$60
        sta     $e505
        lda     $c080           ; RAM read for the call
        jsr     $e500
        sta     $0201           ; A = $77
        jmp     $0380

        org     $0380
stop:   jmp     stop

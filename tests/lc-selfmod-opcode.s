; Plan T3: an opcode that changes at one PC inside HIGH RAM (EOS $EF46
; analogue). The routine at $E300 is LDA #$11 / RTS, then is overwritten with
; LDX #$22 / RTS. Different opcodes, so the store unit needs a site table and
; select_variant_upper().
        org     $300
        lda     $c083           ; RAM read, write enabled, bank 2
        lda     $c083
        lda     #$a9            ; E300: LDA #$11 ; RTS
        sta     $e300
        lda     #$11
        sta     $e301
        lda     #$60
        sta     $e302
        ldx     #0
        jsr     $e300
        sta     $0200           ; A = $11
        lda     #$a2            ; E300: LDX #$22 ; RTS
        sta     $e300
        lda     #$22
        sta     $e301
        lda     #0
        jsr     $e300
        stx     $0201           ; X = $22
        sta     $0202           ; A = 0
        jmp     $0380

        org     $0380
stop:   jmp     stop

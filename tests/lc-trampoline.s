; Plan L6 lc-trampoline, both directions.
; Forward: a RAM routine at $FF55 switches the card to ROM with LDA $C082. Its
; next instruction, $FF58, is then read from ROM (RTS), not the RAM copy (LDX
; #$42). Expected X = 0 after the call.
; Reverse: a bank 1 routine at $D100 switches to bank 2 with LDA $C080. Its next
; instruction, $D103, is then read from bank 2 (LDX #$44), not bank 1 (RTS).
; Expected X = $44 after the call.
        org     $300
        lda     $c081           ; ROM read, write RAM (bank 2)
        lda     $c081
        lda     #$ad            ; FF55: LDA $C082 ; FF58 (RAM): LDX #$42 ; RTS
        sta     $ff55
        lda     #$82
        sta     $ff56
        lda     #$c0
        sta     $ff57
        lda     #$a2
        sta     $ff58
        lda     #$42
        sta     $ff59
        lda     #$60
        sta     $ff5a
        ldx     #0
        lda     $c080           ; RAM read, write protected
        jsr     $ff55
        stx     $0200           ; 0 (ROM RTS at $FF58)

        lda     $c08b           ; bank 1, RAM read, write RAM
        lda     $c08b
        lda     #$ad            ; D100: LDA $C080 ; D105: RTS (bank 1)
        sta     $d100
        lda     #$80
        sta     $d101
        lda     #$c0
        sta     $d102
        lda     #$60
        sta     $d105
        lda     $c083           ; bank 2, RAM read, write RAM
        lda     $c083
        lda     #$a2            ; D103 (bank 2): LDX #$44 ; RTS
        sta     $d103
        lda     #$44
        sta     $d104
        lda     #$60
        sta     $d105
        lda     $c08b           ; bank 1 RAM read again
        ldx     #0
        jsr     $d100
        stx     $0201           ; $44 (bank 2 code at $D103)
        jmp     $0380

        org     $0380
stop:   jmp     stop

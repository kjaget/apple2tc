; Plan T4: the entry opcode of a HIGH routine stays fixed (LDA #$11) while a
; later opcode changes (NOP, then INX). The store unit's fixed-entry check must
; read the mapped store, not s_ram.
        org     $300
        lda     $c083           ; RAM read, write enabled, bank 2
        lda     $c083
        lda     #$a9            ; E310: LDA #$11 ; NOP ; RTS
        sta     $e310
        lda     #$11
        sta     $e311
        lda     #$ea
        sta     $e312
        lda     #$60
        sta     $e313
        ldx     #0
        jsr     $e310
        stx     $0200           ; X = 0
        lda     #$e8            ; E312: INX
        sta     $e312
        jsr     $e310
        stx     $0201           ; X = 1
        sta     $0202           ; A = $11
        jmp     $0380

        org     $0380
stop:   jmp     stop

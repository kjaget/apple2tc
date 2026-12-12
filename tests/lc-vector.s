; Plan L6 lc-vector: BRK through a vector in card RAM (HIGH). The routine at
; $E400 loads $55 into $0203 and returns with RTI.
        org     $300
        lda     $c081
        lda     $c081
        lda     #$00            ; vector $FFFE/$FFFF = $E400
        sta     $fffe
        lda     #$e4
        sta     $ffff
        lda     #$a9            ; E400: LDA #$55 ; STA $0203 ; RTI
        sta     $e400
        lda     #$55
        sta     $e401
        lda     #$8d
        sta     $e402
        lda     #$03
        sta     $e403
        lda     #$02
        sta     $e404
        lda     #$40
        sta     $e405
        lda     $c080           ; RAM read for the vector fetch
        brk     #0
        jmp     $0380

        org     $0380
stop:   jmp     stop

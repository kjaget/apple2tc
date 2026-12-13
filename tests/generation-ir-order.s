; A block writes a new opcode at the entry of the next block and falls into it.
; The next entry has two recorded bodies (LDX #$11 and LDY #$11). The write has
; to happen before the body is selected, in generated IR and generated C.
        org     $300
        jsr     body            ; records the LDX body
        jsr     second
        jmp     done

        org     $320
second: lda     #$a0            ; LDY immediate
        sta     body
body:   ldx     #$11
        stx     $0200
        sty     $0201
        rts

        org     $380
done:   jmp     done

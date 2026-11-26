        org     $300
        jmp     loop

        org     $400
loop:   jmp     loop

        org     $500
asserted:
        rts

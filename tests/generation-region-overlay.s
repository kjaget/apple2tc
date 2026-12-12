; Overlays A and B (64 bytes each, a common 8-byte prefix; they differ in the
; opcodes of the later instructions, which is what the collector notices) are
; copied to $6000
; in the order A, B, A, each followed by a call. Every byte of the area is
; executed in each version, so the second A has exactly the content of the
; first: the plan reuses one version for both. The area initially holds mapped
; filler, which is the uninstalled version 0.
        org     $300
        cld
        ldy     #$00
copya:  lda     $4000,y
        sta     $6000,y
        iny
        cpy     #$40
        bne     copya
        jsr     $6000
        ldy     #$00
copyb:  lda     $4100,y
        sta     $6000,y
        iny
        cpy     #$40
        bne     copyb
        jsr     $6000
        ldy     #$00
copya2: lda     $4000,y
        sta     $6000,y
        iny
        cpy     #$40
        bne     copya2
        jsr     $6000
        jmp     done

        org     $380
done:   jmp     done

        org     $4000
        lda     #$10
        lda     #$11
        lda     #$12
        lda     #$13
        lda     #$14
        lda     #$15
        lda     #$16
        lda     #$17
        lda     #$18
        lda     #$19
        lda     #$1a
        lda     #$1b
        lda     #$1c
        lda     #$1d
        lda     #$1e
        lda     #$1f
        lda     #$20
        lda     #$21
        lda     #$22
        lda     #$23
        lda     #$24
        lda     #$25
        lda     #$26
        lda     #$27
        lda     #$28
        lda     #$29
        lda     #$2a
        lda     #$2b
        lda     #$2c
        lda     #$2d
        sta     $0200
        rts
        org     $4100
        lda     #$10
        lda     #$11
        lda     #$12
        lda     #$13
        ldx     #$34
        ldx     #$35
        ldx     #$36
        ldx     #$37
        ldx     #$38
        ldx     #$39
        ldx     #$3a
        ldx     #$3b
        ldx     #$3c
        ldx     #$3d
        ldx     #$3e
        ldx     #$3f
        ldx     #$40
        ldx     #$41
        ldx     #$42
        ldx     #$43
        ldx     #$44
        ldx     #$45
        ldx     #$46
        ldx     #$47
        ldx     #$48
        ldx     #$49
        ldx     #$4a
        ldx     #$4b
        ldx     #$4c
        ldx     #$4d
        sta     $0201
        rts

; Mapped filler: version 0 of the region, never executed.
        org     $6000
        ds      $40,$ea

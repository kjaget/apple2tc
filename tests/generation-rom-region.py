#!/usr/bin/env python3
# A 4K ROM program for --rom: it copies routine A (opcodes LDA/STA) to $0300,
# calls it, copies routine B (LDX/STX, same length) over it and calls it again,
# then halts. Both routines are 41 bytes of straight-line code.
# Usage: generation-rom-region.py <output.rom>
import sys

rom = bytearray([0xea] * 0x1000)
program = bytes([
    0xa2, 0x00,             # ldx #$00
    0xbd, 0x00, 0xf1,       # copy_a: lda $F100,x
    0x9d, 0x00, 0x03,       # sta $0300,x
    0xe8,                   # inx
    0xe0, 0x29,             # cpx #$29
    0xd0, 0xf5,             # bne copy_a
    0x20, 0x00, 0x03,       # jsr $0300
    0xa2, 0x00,             # ldx #$00
    0xbd, 0x40, 0xf1,       # copy_b: lda $F140,x
    0x9d, 0x00, 0x03,       # sta $0300,x
    0xe8,                   # inx
    0xe0, 0x29,             # cpx #$29
    0xd0, 0xf5,             # bne copy_b
    0x20, 0x00, 0x03,       # jsr $0300
    0x4c, 0x20, 0xf0,       # halt: jmp halt
])
rom[0:len(program)] = program


def routine(load_op, store_op, base):
    out = bytearray()
    for i in range(8):
        out += bytes([load_op, base + i, store_op, 0x00, 0x02 + i])
    return out + bytes([0x60])  # rts


routine_a = routine(0xa9, 0x8d, 0x11)  # lda #imm / sta $02xx
routine_b = routine(0xa2, 0x8e, 0x21)  # ldx #imm / stx $02xx
assert len(routine_a) == len(routine_b) == 0x29
rom[0x100:0x100 + len(routine_a)] = routine_a
rom[0x140:0x140 + len(routine_b)] = routine_b
rom[0xffc:0xffe] = bytes([0x00, 0xf0])  # reset vector -> $F000
with open(sys.argv[1], "wb") as f:
    f.write(rom)

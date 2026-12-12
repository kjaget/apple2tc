#!/usr/bin/env python3
# An 8K ROM ($E000-$FFFF) for the language-card store test (plan Stage L2,
# checkpoint pattern from Section 3.2). The program at $E000 selects read-ROM /
# write-RAM, writes $E0F0 (high RAM, write-enabled), write-protects, writes
# $E0F1 (dropped), and jumps to $E0F0, which is ROM and not the byte written.
# Usage: language-card-store-rom.py <output.rom>
import sys

rom = bytearray([0xEA] * 0x2000)
program = bytes([
    0xAD, 0x81, 0xC0,       # lda $C081   read ROM, write-enable after the second odd access
    0xAD, 0x81, 0xC0,       # lda $C081
    0xA9, 0xEA,             # lda #$EA
    0x8D, 0xF0, 0xE0,       # sta $E0F0   high RAM (write-enabled)
    0xAD, 0x82, 0xC0,       # lda $C082   read ROM, write-protected
    0xA9, 0x55,             # lda #$55
    0x8D, 0xF1, 0xE0,       # sta $E0F1   dropped by write protection
    0x4C, 0xF0, 0xE0,       # jmp $E0F0   executes ROM
])
rom[0:len(program)] = program
rom[0x0F0:0x0F3] = bytes([0x4C, 0xF0, 0xE0])  # ROM at $E0F0: jmp $E0F0
rom[0x1FFC:0x1FFE] = bytes([0x00, 0xE0])      # reset vector -> $E000
with open(sys.argv[1], "wb") as f:
    f.write(rom)

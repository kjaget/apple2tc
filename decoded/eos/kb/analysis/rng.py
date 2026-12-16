#!/usr/bin/env python3
"""EOS random number generator (op 2F, routine $A9C5), as Python.

step(state, c, carry=0) takes the 5 state bytes $A9B9..$A9BD (S9, SA, SB, SC,
SD) and the op argument c (32 bit) and returns (new_state, result).

The generator (all 8-bit, carry chained through ROL, ROL, SBC, ROL, ROL/ADC):
    SD += 1
    E, F, G = SA, SB, SC                      # copies at $A9BE..$A9C0
    SC = ROL(SC, carry) ^ SD
    SB = ROL(SB) - G - (1 - carry)            # SBC with the carry of the ROL
    SA = ROL(SA) ^ F
    S9 = ROL(S9) + E + carry                  # ADC with the carry of the ROL
The routine then computes r = S9S8S7S6 as a 32-bit big-endian number (S9 is
the high byte) and returns ((r mod 10000) * c mod 2^32) // 10000.

With --check FILE the script reads a log of rng.probe (lines "C n IP S9 SA SB
SC SD C32 CARRY" and "R n RESULT") and compares every call.
"""
import argparse
import sys


def step(state, c, carry=0):
    s9, sa, sb, sc, sd = state
    sd = (sd + 1) & 0xFF
    e, f, g = sa, sb, sc

    def rol(v, cin):
        return ((v << 1) | cin) & 0xFF, v >> 7

    sc, carry = rol(sc, carry)
    sc ^= sd
    sb, carry = rol(sb, carry)
    t = sb - g - (1 - carry)
    sb, carry = t & 0xFF, 1 if t >= 0 else 0
    sa, carry = rol(sa, carry)
    sa ^= f
    s9, carry = rol(s9, carry)
    s9 = (s9 + e + carry) & 0xFF
    r = (s9 << 24) | (sa << 16) | (sb << 8) | sc
    result = (((r % 10000) * c) & 0xFFFFFFFF) // 10000
    return (s9, sa, sb, sc, sd), result


def check(path):
    calls = {}
    state = None
    n_ok = 0
    carries = set()
    for line in open(path):
        w = line.split()
        if not w:
            continue
        if w[0] == "C":
            n = int(w[1])
            st = tuple(int(x, 16) for x in w[3:8])
            c = int(w[8], 16)
            carries.add(int(w[9]))
            calls[n] = (st, c, int(w[9]))
        elif w[0] == "R":
            n = int(w[1])
            st, c, carry = calls[n]
            new, res = step(st, c, carry)
            if res != int(w[2], 16):
                print("MISMATCH call %d: state %s c %08X got %08X want %s"
                      % (n, st, c, res, w[2]))
                return 1
            n_ok += 1
    print("%d calls reproduced; carry on entry: %s" % (n_ok, sorted(carries)))
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--check", metavar="LOG", help="compare against an rng.probe log")
    args = ap.parse_args()
    if args.check:
        return check(args.check)
    ap.print_help()
    return 0


if __name__ == "__main__":
    sys.exit(main())

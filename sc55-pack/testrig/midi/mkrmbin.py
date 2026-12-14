#!/usr/bin/env python3
"""mkrmbin.py SCRIPT.TXT RM.BIN - MPUPLAY script -> RMPLAY.COM pairs (gamecap.sh rm): Dxx = 0 xx, Cxx = 1 xx, A = 2 0,
Wn = 3 n (n > 255 split into several waits)."""
import sys
o = bytearray()
for t in open(sys.argv[1]).read().split():
    k, v = t[0], t[1:]
    if k == 'D': o += bytes((0, int(v, 16)))
    elif k == 'C': o += bytes((1, int(v, 16)))
    elif k == 'A': o += bytes((2, 0))
    elif k == 'W':
        n = int(v)
        while n > 0: o += bytes((3, min(n, 255))); n -= 255
open(sys.argv[2], 'wb').write(o); print(len(o) // 2, 'pairs')

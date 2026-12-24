#!/usr/bin/env python3
"""shorten.py IN.dbf OUT.dbf N - the first N records of a table"""
import struct, sys
d = bytearray(open(sys.argv[1], 'rb').read())
n, head, size = struct.unpack('<IHH', d[4:12])
n = min(n, int(sys.argv[3]))
d[4:8] = n.to_bytes(4, 'little')
open(sys.argv[2], 'wb').write(d[:head + n * size] + b'\x1a')

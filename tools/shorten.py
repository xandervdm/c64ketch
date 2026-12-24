#!/usr/bin/env python3
"""shorten.py IN.dbf OUT.dbf N - the first N records of a table"""
import struct, sys


def first(data, want):
    d = bytearray(data)
    n, head, size = struct.unpack('<IHH', d[4:12])
    n = min(n, want)
    d[4:8] = n.to_bytes(4, 'little')
    return bytes(d[:head + n * size] + b'\x1a')


if __name__ == '__main__':
    open(sys.argv[2], 'wb').write(first(open(sys.argv[1], 'rb').read(), int(sys.argv[3])))

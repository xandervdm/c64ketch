"""session_tools.py - reading a disk image and a .DBF"""
import os, struct, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'tools'))
from disk import files


def table(data):
    n, head, size = struct.unpack('<IHH', data[4:12])
    assert len(data) in (head + n * size, head + n * size + 1), 'length of the .dbf'
    fields, at = [], 1
    for i in range(32, head - 1, 32):
        if data[i] == 13:
            break
        fields.append((data[i:i + 11].split(b'\0')[0].decode(), at, data[i + 16]))
        at += data[i + 16]
    return [dict([('deleted', data[head + r * size:][:1] == b'*')] + [(f, data[head + r * size + a:][:l].decode('cp437')) for f, a, l in fields])
            for r in range(n)]

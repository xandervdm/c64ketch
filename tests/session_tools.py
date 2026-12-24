"""session_tools.py - reading a disk image and a .DBF"""
import struct


def files(image):
    """name -> contents of a .d64"""
    d, out = open(image, 'rb').read(), {}
    size = lambda t: 21 if t < 18 else 19 if t < 25 else 18 if t < 31 else 17
    at = lambda t, s: (sum(map(size, range(1, t))) + s) * 256
    used = set()
    entries, t, s = [], 18, 1
    while t:                                    # the blocks of the directory
        b = d[at(t, s):][:256]
        entries += [b[i * 32:][:32] for i in range(8)]
        t, s = b[0], b[1]
    for e in entries:
        if not e[2] & 0x80:
            continue
        t, s, o = e[3], e[4], b''
        while t:
            assert (t, s) not in used, 'a block in two files'
            used.add((t, s))
            b = d[at(t, s):][:256]
            o += b[2:] if b[0] else b[2:b[1] + 1]
            t, s = b[0], b[1]
        out[e[5:21].rstrip(b'\xa0').decode()] = o
    return out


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

"""screen.py - the 80 column screen in a memory dump of tests/c64: as text, and as a picture."""
import struct, zlib

COLOURS = [0x000000, 0xffffff, 0x813338, 0x75cec8, 0x8e3c97, 0x56ac4d, 0x2e2c9b, 0xedf171,
           0x8e5029, 0x553800, 0xc46c71, 0x4a4a4a, 0x7b7b7b, 0xa9ff9f, 0x706deb, 0xb2b2b2]


def text(mem, inverse=False):
    """25 lines. inverse: also a list of the places where characters are inverted"""
    font, found = mem[0xdc00:0xe000], {}
    for c in list(range(32, 127)) + list(range(128, 255)) + list(range(1, 32)):
        rows = [font[r * 128 + (c & 127)] for r in range(8)]
        found.setdefault(bytes(b & 15 if c > 127 else b >> 4 for b in rows), c)
    lines, inv = [], []
    for y in range(25):
        line = ''
        for x in range(80):
            at = 0xe000 + y * 320 + x // 2 * 8
            g = bytes(b & 15 if x & 1 else b >> 4 for b in mem[at:at + 8])
            c = found.get(g)
            if c is None:
                c = found.get(bytes(b ^ 15 for b in g))
                inv.append((x, y))
            line += bytes((c,)).decode('cp437') if c else '\ufffd'
        lines.append(line.rstrip())
    return ('\n'.join(lines), inv) if inverse else '\n'.join(lines)


def png(mem, name, zoom=2):
    rows = []
    for y in range(200):
        row = b''
        for x in range(40):
            b = mem[0xe000 + y // 8 * 320 + x * 8 + y % 8]
            attr = mem[0xcc00 + y // 8 * 40 + x]
            for i in range(8):
                row += COLOURS[attr >> 4 if b >> (7 - i) & 1 else attr & 15].to_bytes(3, 'big') * zoom
        rows += [b'\0' + row] * zoom
    part = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    open(name, 'wb').write(b'\x89PNG\r\n\x1a\n' + part(b'IHDR', struct.pack('>IIBBBBB', 320 * zoom, 200 * zoom, 8, 2, 0, 0, 0))
                           + part(b'IDAT', zlib.compress(b''.join(rows))) + part(b'IEND', b''))

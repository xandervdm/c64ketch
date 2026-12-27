#!/usr/bin/env python3
"""disk.py [-keep] IMAGE.d64 NAME=FILE ... - make a 1541 disk image. A .bas file is turned into a BASIC program.
-keep: the tables and indexes on the image that is there now stay on it, and other files that are not in the list and not of a program."""
import os, re, sys

TOKENS = '''end for next data input# input dim read let goto run if restore gosub return rem stop on wait load save
verify def poke print# print cont list clr cmd sys open close get new tab( to fn spc( then not step + - * / ^ and or >
= < sgn int abs usr fre pos sqr rnd log exp cos sin tan atn peek len str$ val asc chr$ left$ right$ mid$ go'''.split()


def basic(text):
    """BASIC V2 in lower case to a .prg"""
    out, at = bytearray(b'\x01\x08'), 0x801
    for line in text.splitlines():
        if not line.strip():
            continue
        no, rest = re.match(r'(\d+) ?(.*)', line).groups()
        code, i, quoted = bytearray(), 0, False
        while i < len(rest):
            t = None if quoted else next((t for t in TOKENS if rest.startswith(t, i)), None)
            if t:
                code.append(0x80 + TOKENS.index(t))
                i += len(t)
            else:
                quoted ^= rest[i] == '"'
                code += rest[i].upper().encode()
                i += 1
        at += len(code) + 5
        out += at.to_bytes(2, 'little') + int(no).to_bytes(2, 'little') + code + b'\0'
    return bytes(out + b'\0\0')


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


def image(files, title='KETCH'):
    size = lambda t: 21 if t < 18 else 19 if t < 25 else 18 if t < 31 else 17
    start, n = {}, 0
    for t in range(1, 36):
        start[t] = n
        n += size(t)
    data = bytearray(n * 256)
    free = {t: set(range(size(t))) for t in range(1, 36)}

    def put(t, s, block):
        data[(start[t] + s) * 256:(start[t] + s) * 256 + len(block)] = block
        free[t].discard(s)
    tracks = [t for d in range(1, 18) for t in (18 - d, 18 + d) if 1 <= t <= 35]
    entries = []
    for name, content in files:
        parts = [content[i:i + 254] for i in range(0, len(content), 254)] or [b'']
        places, s = [], 0
        for t in tracks:                        # every tenth sector: what a 1541 can keep up with
            while free[t] and len(places) < len(parts):
                while s % size(t) not in free[t]:
                    s += 1
                s %= size(t)
                places.append((t, s))
                free[t].discard(s)
                s += 10
        if len(places) < len(parts):
            sys.exit('the disk is full')
        for i, p in enumerate(parts):
            link = bytes(places[i + 1]) if i + 1 < len(parts) else bytes((0, len(p) + 1))
            put(*places[i], link + p)
        entries.append(b'\x82' + bytes(places[0]) + name.upper().encode()[:16].ljust(16, b'\xa0') + bytes(9)
                       + len(parts).to_bytes(2, 'little'))
    free[18].discard(0)
    dirs = [s for first in (1, 2, 3) for s in range(first, 19, 3)]          # 1 4 7 ... 2 5 8 ...: all of track 18
    if len(entries) > 144:
        sys.exit('more than 144 files')
    for k in range(0, max(len(entries), 1), 8):
        more = len(entries) > k + 8
        put(18, dirs[k // 8], bytes((18, dirs[k // 8 + 1]) if more else (0, 255)) + b'\0\0'.join(entries[k:k + 8]))
    bam = bytearray(b'\x12\x01\x41\0')
    for t in range(1, 36):
        bam += bytes((len(free[t]),)) + sum(1 << s for s in free[t]).to_bytes(3, 'little')
    bam += title.encode().ljust(18, b'\xa0') + b'01\xa02A' + b'\xa0' * 4
    put(18, 0, bam)
    return bytes(data)


def contents(data):
    """name -> contents of an image"""
    size = lambda t: 21 if t < 18 else 19 if t < 25 else 18 if t < 31 else 17
    at = lambda t, s: (sum(map(size, range(1, t))) + s) * 256
    out, t, s, guard = {}, 18, 1, 0
    entries = []
    while t and guard < 20:
        b = data[at(t, s):][:256]
        entries += [b[i * 32:][:32] for i in range(8)]
        t, s, guard = b[0], b[1], guard + 1
    for e in entries:
        if e[2] & 0x80:
            t, s, o = e[3], e[4], b''
            while t and len(o) < 200000:
                b = data[at(t, s):][:256]
                o += b[2:] if b[0] else b[2:b[1] + 1]
                t, s = b[0], b[1]
            out[e[5:21].rstrip(b'\xa0').decode('latin1')] = o
    return out


if __name__ == '__main__':
    files = []
    keep = '-keep' in sys.argv
    if keep:
        sys.argv.remove('-keep')
    for a in sys.argv[2:]:
        name, f = a.split('=')
        files.append((name, basic(open(f).read()) if f.endswith('.bas') else open(f, 'rb').read()))
    if keep and os.path.exists(sys.argv[1]):
        there = {n.upper() for n, _ in files}
        for n, d in contents(open(sys.argv[1], 'rb').read()).items():
            if n not in there and not re.search(r'\.K[PLR]$|^KETCH\.', n):
                files.append((n, d))
    open(sys.argv[1], 'wb').write(image(files))
    print(sys.argv[1] + ': ' + ', '.join(n for n, _ in files))

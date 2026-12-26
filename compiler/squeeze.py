"""squeeze.py - makes a program file smaller: on a stock 1541 every 400 bytes less is a second of loading.
squeeze(prg) gives a new .prg that unpacks itself when it is RUN: then the memory is as if the old one had been loaded.

HOW IT IS PACKED: pieces of two kinds, single bytes and copies of what was there before. The bits come from a byte that is
fetched when it is needed, the highest one first; whole bytes stand between them. A number from 1 is written as pairs of
bits: 0 and the next digit in binary, until a 1 (the first digit, always 1, isn't written).

    first            bytes
    after bytes      bit 0: copy from as far back as the last time, length            bit 1: copy
    after a copy     bit 0: bytes                                                     bit 1: copy
    bytes            how many, and the bytes
    copy             high byte of the distance + 1 (256: the end), low byte of the distance - 1, length - 1

UNPACKING: a small program moves the packed data to the end of the RAM below $CF00, and itself to $CF00. Then it writes from
$0801 up. That may run into the packed data only behind the place that is being read: squeeze() checks it.
"""
import re

HIGH = 0xcf00           # here the unpacker works
CHAIN = 400             # how many earlier places are tried for a copy: more is slower, and hardly smaller
PIECE = 4               # every piece counts this many bits more than it takes: fewer pieces are unpacked quicker


def bits_of(n):
    return 2 * n.bit_length() - 1


def parse(data):
    """The best pieces for data, more or less: ('b', length) or (distance, length)"""
    n = len(data)
    INF = 1 << 60
    # the cheapest way to get to each place, when the last piece was bytes, or a copy: cost, last distance, length, came from
    byte_way, copy_way = [(INF, 0, 0, 0)] * (n + 1), [(INF, 0, 0, 0)] * (n + 1)
    copy_way[0] = (0, 0, 0, 0)
    begin = 0                                   # where the best row of bytes to here began
    places = {}
    for at in range(n + 1):
        i = at
        if i:
            cost = lambda j: copy_way[j][0] + 1 + PIECE + bits_of(i - j) + 8 * (i - j)
            if cost(i - 1) <= cost(begin):
                begin = i - 1
            byte_way[i] = (cost(begin), copy_way[begin][1], i - begin, begin)
        if i == n:
            break
        most = min(n - at, 4096)
        b, c = byte_way[i], copy_way[i]
        if b[0] < INF and b[1] and b[1] <= at:  # the same distance as before
            d, m = b[1], 0
            while m < most and data[at + m] == data[at + m - d]:
                m += 1
            for k in range(1, m + 1) if m < 40 else list(range(1, 40)) + [m]:
                v = b[0] + 1 + PIECE + bits_of(k)
                if v < copy_way[i + k][0]:
                    copy_way[i + k] = (v, d, k, ~i)
        base, way = min((b[0], 'b'), (c[0], 'c'))
        old = b[1] if way == 'b' else c[1]
        got = 1
        key = data[at:at + 2]
        for p in reversed(places.get(key, [])[-CHAIN:]):
            d = at - p
            if d > 0x7f00:
                break
            if got > 1 and got < most and data[p + got] != data[at + got]:
                continue
            m = 2
            while m < most and data[p + m] == data[at + m]:
                m += 1
            if m > got and m <= most:
                head = base + 1 + PIECE + bits_of(((d - 1) >> 8) + 1) + 8
                for k in range(max(got, 1) + 1, m + 1) if m < 40 else [x for x in range(got + 1, 40)] + [m]:
                    v = head + bits_of(k - 1)
                    if v < copy_way[i + k][0]:
                        copy_way[i + k] = (v, d, k, i if way == 'b' else -1 - i - (1 << 40))
                got = m
        if len(key) == 2:
            places.setdefault(key, []).append(at)
    # and back: which pieces were it
    out, i = [], n
    way = 'b' if byte_way[n][0] < copy_way[n][0] else 'c'
    while i > 0:
        if way == 'b':
            _, _, k, j = byte_way[i]
            out.append(('b', k))
            i, way = j, 'c'
        else:
            _, d, k, j = copy_way[i]
            out.append((d, k))
            if j >= 0:                          # a new distance, after bytes
                i, way = j, 'b'
            elif j < -(1 << 39):                # ... after a copy
                i, way = -1 - j - (1 << 40), 'c'
            else:                               # the same distance, after bytes
                i, way = ~j, 'b'
    return out[::-1]


class Writer:
    def __init__(self):
        self.out, self.mask, self.at = bytearray(), 0, 0

    def bit(self, b):
        if not self.mask:
            self.at, self.mask = len(self.out), 128
            self.out.append(0)
        if b:
            self.out[self.at] |= self.mask
        self.mask >>= 1

    def number(self, n):
        for c in bin(n)[3:]:
            self.bit(0)
            self.bit(c == '1')
        self.bit(1)


def write(data, pieces):
    w, at, last, before = Writer(), 0, 0, 'c'
    first = True
    for d, k in pieces:
        if d == 'b':
            if not first:
                w.bit(0)
            w.number(k)
            w.out += data[at:at + k]
            before = 'b'
        else:
            if before == 'b' and d == last:
                w.bit(0)
                w.number(k)
            else:
                w.bit(1)
                w.number(((d - 1) >> 8) + 1)
                w.out.append((d - 1) & 255)
                w.number(k - 1)
            last, before = d, 'c'
        at += k
        first = False
    w.bit(1)
    w.number(256)
    return bytes(w.out)


def unpack(p):
    """What the C64 does. Returns the data, and how much room there must be between the ends of the two"""
    out, at, bits, room = bytearray(), 0, 128, 0

    def byte():
        nonlocal at
        at += 1
        return p[at - 1]

    def bit():
        nonlocal bits
        if bits & 255 == 128:
            bits = byte() << 1 | 1
        else:
            bits = bits << 1
        r = bits >> 8 & 1
        bits &= 255
        return r

    def number():
        n = 1
        while not bit():
            n = n * 2 + bit()
        return n
    d = 0
    n = number()
    while True:
        for _ in range(n):
            out.append(byte())
        room = max(room, len(out) - at)
        new = bit()
        while True:
            if new:
                h = number()
                if h == 256:
                    return bytes(out), room + at - len(out)
                d = (h - 1) * 256 + byte() + 1
                n = number() + 1
            else:
                n = number()
            for _ in range(n):
                out.append(out[-d])
            room = max(room, len(out) - at)
            new = bit()
            if not new:
                break
        n = number()


# ---- The program on the C64 ----
# $02: the bits, $03/$04: a length, $05/$06: the distance - 1, $F9: from where a copy comes, $FB: the packed data, $FD: where to
UNPACKER = '''
        lda #$36            ; RAM instead of BASIC
        sta $01
        lda #$80
        sta $02
        ldy #0              ; Y is 0 all the time, except in the loops that copy
bytes:  jsr number
        ldx $04
        beq b2
b1:     lda ($fb),y         ; parts of 256
        sta ($fd),y
        iny
        bne b1
        inc $fc
        inc $fe
        dex
        bne b1
b2:     lda $03
        beq b5
b3:     lda ($fb),y
        sta ($fd),y
        iny
        cpy $03
        bne b3
        tya
        clc
        adc $fb
        sta $fb
        bcc b4
        inc $fc
b4:     jsr move
b5:     asl $02
        bne b6
        jsr more
b6:     bcs new
        jsr number          ; the same distance
        jmp copy
new:    jsr number
        ldx $04
        bne end
        tax
        dex
        stx $06
        lda ($fb),y
        sta $05
        inc $fb
        bne n1
        inc $fc
n1:     jsr number
        inc $03
        bne copy
        inc $04
copy:   lda $fd
        clc
        sbc $05
        sta $f9
        lda $fe
        sbc $06
        sta $fa
        ldx $04
        beq c2
c1:     lda ($f9),y
        sta ($fd),y
        iny
        bne c1
        inc $fa
        inc $fe
        dex
        bne c1
c2:     lda $03
        beq c4
c3:     lda ($f9),y
        sta ($fd),y
        iny
        cpy $03
        bne c3
        jsr move
c4:     asl $02
        bne c5
        jsr more
c5:     bcs new
        jmp bytes
end:    lda #$37
        sta $01
        jmp $080d
move:   tya                 ; the place to write to: Y further, and Y is 0 again
        clc
        adc $fd
        sta $fd
        bcc m1
        inc $fe
m1:     ldy #0
        rts
number: lda #0              ; to $03/$04, and the low byte is in A
        sta $04
        lda #1
g1:     asl $02
        bne g2
        jsr more
g2:     bcs g4
        asl $02
        bne g3
        jsr more
g3:     rol
        rol $04
        jmp g1
g4:     sta $03
        rts
more:   tax                 ; the next byte with bits; the carry is 1 now, and becomes the mark for the end of them
        lda ($fb),y
        inc $fb
        bne g5
        inc $fc
g5:     rol
        sta $02
        txa
        rts
'''
# (it is at $080D when it starts. FROM: the packed data, TO: where it goes; whole parts of 256 bytes, the last one first)
MOVER = '''
        ldx #0
v1:     lda $UNPACKER,x
        sta $cf00,x
        inx
        bne v1
        lda #<$FROMLAST
        sta $fb
        lda #>$FROMLAST
        sta $fc
        lda #<$TOLAST
        sta $fd
        lda #>$TOLAST
        sta $fe
        ldx #$PAGES
        ldy #0
v2:     lda ($fb),y
        sta ($fd),y
        iny
        bne v2
        dec $fc
        dec $fe
        dex
        bne v2
        lda #<$TO
        sta $fb
        lda #>$TO
        sta $fc
        lda #$01
        sta $fd
        lda #$08
        sta $fe
        jmp $cf00
'''
CODES = {'lda #': 0xa9, 'ldx #': 0xa2, 'ldy #': 0xa0, 'lda z': 0xa5, 'ldx z': 0xa6, 'sta z': 0x85, 'stx z': 0x86, 'lda (': 0xb1, 'sta (': 0x91,
         'lda x': 0xbd, 'sta x': 0x9d, 'inc z': 0xe6, 'dec z': 0xc6, 'asl z': 0x06, 'rol z': 0x26, 'ora z': 0x05, 'sbc z': 0xe5, 'rol': 0x2a,
         'adc z': 0x65, 'cpy z': 0xc4,
         'inx': 0xe8, 'dex': 0xca, 'iny': 0xc8, 'tax': 0xaa, 'txa': 0x8a, 'tya': 0x98, 'clc': 0x18, 'rts': 0x60, 'jsr': 0x20, 'jmp': 0x4c,
         'bne': 0xd0, 'beq': 0xf0, 'bcs': 0xb0, 'bcc': 0x90}


def assemble(text, at):
    """Just what the two above need"""
    out, names, later = bytearray(), {}, []
    for line in text.splitlines():
        line = line.split(';')[0]
        m = re.match(r'(\w+):(.*)', line)
        if m:
            names[m[1]], line = at + len(out), m[2]
        if not line.strip():
            continue
        op, _, arg = line.strip().partition(' ')
        arg = arg.strip()
        if not arg:
            out.append(CODES[op])
        elif op in ('jsr', 'jmp', 'bne', 'beq', 'bcs', 'bcc'):
            out.append(CODES[op])
            later.append((len(out), op, arg))
            out += bytes(2 if op[0] == 'j' else 1)
        elif arg[0] == '#':
            v = arg[1:]
            half = v[0] if v[0] in '<>' else ''
            v = v.lstrip('<>')
            v = int(v[1:], 16) if v[0] == '$' else int(v)
            out += bytes((CODES[op + ' #'], v >> 8 if half == '>' else v & 255))
        elif arg[0] == '(':
            out += bytes((CODES[op + ' ('], int(arg[2:4], 16)))
        elif arg.endswith(',x'):
            out += bytes((CODES[op + ' x'],)) + int(arg[1:-2], 16).to_bytes(2, 'little')
        else:
            out += bytes((CODES[op + ' z'], int(arg[1:], 16)))
    for i, op, arg in later:
        to = int(arg[1:], 16) if arg[0] == '$' else names[arg]
        if op[0] == 'j':
            out[i:i + 2] = to.to_bytes(2, 'little')
        else:
            assert -128 <= to - (at + i + 1) < 128
            out[i] = to - (at + i + 1) & 255
    return bytes(out)


def squeeze(prg):
    """The packed program. None: it can't be done, use it as it is"""
    assert prg[:2] == b'\x01\x08' and prg[2:14] == bytes.fromhex('0b080a009e323036310000 00'.replace(' ', '')), 'not a program of Ketch'
    data = prg[2:]
    packed = write(data, parse(data))
    back, room = unpack(packed)
    if back != data:
        raise AssertionError('squeeze: it does not come back as it was')
    stub = assemble(UNPACKER, HIGH)
    mover = lambda d: assemble(re.sub(r'\$(UNPACKER|FROMLAST|TOLAST|PAGES|TO)\b', lambda m: '$%04x' % d[m[1]] if m[1] != 'PAGES' else '$%02x' % d['PAGES'], MOVER), 0x80d)
    size = len(mover(dict(UNPACKER=0, FROMLAST=0, TOLAST=0, PAGES=1, TO=0)))
    start = 0x80d + size + len(stub)
    pages = (len(packed) + 255) // 256
    to = HIGH - pages * 256
    if to + len(packed) - (0x801 + len(data)) < room or start + pages * 256 > 0xa000 or to < start + 256:
        return None
    code = mover(dict(UNPACKER=0x80d + size, FROMLAST=start + (pages - 1) * 256, TOLAST=to + (pages - 1) * 256, PAGES=pages, TO=to))
    out = prg[:14] + code + stub + packed
    return out if len(out) < len(prg) else None

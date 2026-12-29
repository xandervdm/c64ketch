#!/usr/bin/env python3
"""indexes.py [rounds] - INDEX ON, SEEK, SKIP in order, and changes, against a simple model in Python.

Programs are made at random: they change a table and print where they are after every step. The model
does the same with a list. In the end the table and the .64X file on the disk must be right."""
import os, random, struct, sys
import run, ketch
from session_tools import files, table

CP = 'cp437'
FIELDS = [('NAME', 'C', 14, 0), ('AMOUNT', 'N', 8, 2), ('BORN', 'D', 8, 0)]
WORDS = 'Smith smithers SMITH Jones Zeilstra Aalto Mc Donald MacDonald O\'Brien van_der_Berg Li Lee'.split()


def make(records):
    """A .DBF of [name, amount, date]"""
    size = 1 + sum(f[2] for f in FIELDS)
    head = struct.pack('<BBBBIHH20x', 3, 126, 12, 24, len(records), 32 * (len(FIELDS) + 1) + 1, size)
    for n, t, l, d in FIELDS:
        head += n.encode().ljust(11, b'\0') + t.encode() + bytes(4) + bytes((l, d)) + bytes(14)
    return head + b'\r' + b''.join(b' ' + row(r) for r in records) + b'\x1a'


def row(r):
    return r[0].ljust(14).encode(CP) + (b'%8.2f' % r[1]) + r[2].encode()


def upper(s):
    return ''.join(chr(ord(c) - 32) if 'a' <= c <= 'z' else c for c in s)


def key(r, f):
    """What it is sorted by: 10 characters of the text, or the value"""
    return (upper(r[0]) + ' ' * 10)[:10].encode(CP) if f == 0 else r[f]


def value(rng, f):
    if f == 0:
        return (rng.choice(WORDS) + rng.choice(['', ' ' + rng.choice(WORDS), str(rng.randrange(30))]))[:14].strip()
    if f == 1:
        return round(rng.choice((1, 1, 1, -1)) * rng.randrange(1000000) / 100, 2) if rng.random() < .8 else float(rng.randrange(5))
    return '%04d%02d%02d' % (rng.randrange(1930, 2030), rng.randrange(1, 13), rng.randrange(1, 29))


def literal(v, f):
    return '"%s"' % v if f == 0 else '(%s)' % ('%.2f' % v) if f == 1 else 'CTOD("%s/%s/%s")' % (v[6:], v[4:6], v[:4])


def check_index(dbf, idx, f):
    n, head, size = struct.unpack('<IHH', dbf[4:12])
    recs = [dbf[head + i * size:][:size] for i in range(n)]
    at, l = [(1, 10), (15, 8), (23, 8)][f]
    want = []
    for i, r in enumerate(recs):
        k = r[at:at + l]
        if f == 1 and b'-' in k:
            k = bytes(0x1f if c == 45 else 0x3f - c for c in k)
        k = bytes(c - 32 if 97 <= c <= 122 else c for c in k).ljust(10)
        want.append((k, i))
    got = [(idx[12 + 12 * i:22 + 12 * i], int.from_bytes(idx[22 + 12 * i:24 + 12 * i], 'little')) for i in range((len(idx) - 12) // 12)]
    return got == sorted(want)


def script(rng, f, count, steps, name='test'):
    """A program that works with one table: (the .dbf, its first lines, its steps, the records in the end). A step is
    (its lines, what it must print, the name in the record where it ends, SOFTSEEK at its begin)"""
    recs = [[value(rng, 0), value(rng, 1), value(rng, 2)] for _ in range(count)]
    data = make(recs)
    big = count > 200
    src = ['USE ' + name, 'INDEX ON %s TO %s' % (('UPPER(name)', 'amount', 'DTOS(born)')[f], name)]
    first, out, src, soft, cur = src, [], [], False, None
    order = lambda: sorted(range(len(recs)), key=lambda i: (key(recs[i], f), i))
    # where: the place in the order; cur: the record, or None at EOF
    cur = order()[0]
    known_place = True
    begin = recs[cur][0]
    for _ in range(steps):
        op = rng.choice('SSSSkkkkTBGgRRAAoC')
        src, soft_was = [], soft
        found = None
        if op == 'S':
            if rng.random() < .6:
                v = rng.choice(recs)[f]
                if f == 0 and rng.random() < .5:
                    v = v[:rng.randrange(1, len(v) + 1)]
            else:
                v = value(rng, f)
            src.append('SEEK ' + (literal(v, f) if f else 'UPPER(%s)' % literal(v, 0)))
            if f == 0:
                # Beyond 10 characters records are in the order of their numbers: the first that begins with it
                u = upper(v)
                hits = [i for i in order() if upper(recs[i][0]).ljust(14).startswith(u)]
                after = [i for i in order() if key(recs[i], 0) >= u.encode(CP)[:10]]
            else:
                hits = [i for i in order() if recs[i][f] == v]
                after = [i for i in order() if recs[i][f] > v]
            found = bool(hits)
            if f == 0 and len(v) > 10 and not hits and soft:
                src.append('GO TOP')                # (where exactly is not defined)
                found, cur = None, order()[0]
                src[-2] = '* ' + src[-2]
            else:
                cur = hits[0] if hits else after[0] if soft and after else None
        elif op == 'k':
            n = rng.choice((1, 1, 1, -1, -1, 2, -3, 10, -10))
            src.append('SKIP %d' % n)
            o = order()
            p = (o.index(cur) if cur is not None else len(o)) + n
            cur = o[max(p, 0)] if p < len(o) else None
        elif op in 'TB':
            src.append('GO TOP' if op == 'T' else 'GO BOTTOM')
            cur = order()[0 if op == 'T' else -1]
        elif op in 'Gg':
            cur = rng.randrange(len(recs))
            src.append('GO %d' % (cur + 1))
        elif op in 'RA':
            if op == 'A':
                src.append('APPEND BLANK')
                recs.append(['', 0.0, ' ' * 8])
                cur = len(recs) - 1
                new = [value(rng, i) for i in range(3)]
                src.append('REPLACE name WITH %s, amount WITH %s, born WITH %s' % tuple(literal(v, i) for i, v in enumerate(new)))
                recs[cur] = new
            elif cur is not None:
                g = rng.randrange(3)
                recs[cur][g] = value(rng, g)
                src.append('REPLACE %s WITH %s' % (FIELDS[g][0], literal(recs[cur][g], g)))
            if big:                                 # (its order only changes with the next search or COMMIT)
                src.append(rng.choice(('COMMIT', 'GO TOP')))
                if src[-1] == 'GO TOP':
                    cur = order()[0]
        elif op == 'o':
            soft = not soft
            src.append('SET SOFTSEEK ' + ('ON' if soft else 'OFF'))
        else:
            src.append('COMMIT')
        if found is None:
            src.append('? RECNO(), EOF(), name')
        else:
            src.append('? RECNO(), EOF(), name, FOUND()')
        r = ['' if cur is None else recs[cur][0]]
        want = (' '.join(('%d %s %s' % (len(recs) + 1 if cur is None else cur + 1, '.T.' if cur is None else '.F.', r[0])).split()
                             + ([] if found is None else ['.T.' if found else '.F.'])))
        out.append((src, want, r[0], soft_was))
    o = order()
    return data, first, out, recs, begin, ' '.join(('%d %s' % (o[0] + 1, recs[o[0]][0])).split())


def one(seed, count, steps):
    rng = random.Random(seed)
    f = seed % 3
    data, src, out, recs, _, top = script(rng, f, count, steps)
    want = [w for _, w, _, _ in out]
    for lines, _, _, _ in out:
        src += lines
    src.append('IF .T.\n   USE test INDEX test\n   ? "again", RECNO(), TRIM(name)\nENDIF')
    want.append('again ' + top)
    p = ketch.Compiler('\n'.join(src)).compile()
    name = 'index%d' % seed
    text, how = run.run_pcode(name, p, '-dTEXT_ONLY', disk=[('test.dbf', data)],
                             more=((), ('-sd',), ('-folder',))[seed // 3 % 3])   # (a 1541, one like an SD2IEC, a folder in VICE)
    got = [' '.join(l.split()) for l in text.replace('Press a key', '').split('\n') if l.strip()]
    if got != want or not how.startswith('back to BASIC'):
        steps_ = [l for l in src[2:]]
        for i, (g, w) in enumerate(zip(got + ['nothing'] * len(want), want)):
            if g != w:
                k = [j for j, l in enumerate(steps_) if l.startswith('?')][i]
                return 'seed %d, step %d: %s\n  gave   %s\n  wanted %s  (%s)' % (seed, i, ' / '.join(steps_[max(0, k - 4):k]), g, w, how.strip())
        return 'seed %d: %s %s' % (seed, got[len(want):], how)
    d = files(os.path.join(run.OUT, name + '.d64'))
    return check_disk(d, 'TEST', recs, f, seed) or files_left(d, ['TEST'], seed)


def check_disk(d, name, recs, f, seed):
    new = d[name + '.DBF']
    n, head, size = struct.unpack('<IHH', new[4:12])
    if n != len(recs) or any(new[head + i * size:][:size] != b' ' + row(r) for i, r in enumerate(recs)):
        return 'seed %d: the table on the disk is wrong' % seed
    if not check_index(new, d[name + '.64X'], f):
        return 'seed %d: the index on the disk is wrong' % seed


def files_left(d, names, seed):
    if set(d) - {n + e for n in names for e in ('.DBF', '.64X')} - {'KETCH.' + x for x in ('OPEN', 'SAVE', 'INDEX', 'BIG', 'MERGE', 'PRINT', 'FILES', 'COPY', 'GAME', 'EXTRA', 'TEXT')}:
        return 'seed %d: files left: %s' % (seed, list(d))


def main():
    rounds = int(sys.argv[1]) if len(sys.argv) > 1 else 4
    import concurrent.futures
    run.build('-dTEXT_ONLY')
    jobs = [(s, 12 + s * 7 % 60, 90) for s in range(rounds * 3)] + [(1000 + s, 201 + s * 53 % 400, 40) for s in range(rounds * 3)]
    bad = 0
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as ex:
        for r in ex.map(lambda j: one(*j), jobs):
            if r:
                bad += 1
                if bad < 6:
                    print(r)
    print('%d random index programs, %s' % (len(jobs), '%d FAILED' % bad if bad else 'all right'))
    return bad != 0


if __name__ == '__main__':
    sys.exit(main())

#!/usr/bin/env python3
"""random_numbers.py [rounds] [seed] - thousands of random calculations, compared with Python.

Oscar64 now and then makes wrong machine code; a few chosen examples don't find that.
What must come out is worked out here with Python's Decimal, by the rules in docs/LANGUAGE.md.
"""
import datetime, random, sys
from decimal import Decimal as Dec, ROUND_HALF_UP, getcontext
import run
import ketch

getcontext().prec = 60
MAX = 0x7fffffff


def rnd(v, dec):
    return v.quantize(Dec(1).scaleb(-dec), ROUND_HALF_UP)


def scaled(v, dec):
    return int(v.scaleb(dec))


class Num:
    """A number as the runtime has it: value, decimals it has, decimals it shows"""
    def __init__(self, v, dec, show):
        self.v, self.dec, self.show = v, dec, show


def align(a, b):
    lo, hi = (a, b) if a.dec <= b.dec else (b, a)
    while lo.dec < hi.dec and abs(scaled(lo.v, lo.dec)) <= 214748364:
        lo = Num(lo.v, lo.dec + 1, lo.show)
    if hi.dec > lo.dec:
        hi = Num(rnd(hi.v, lo.dec), lo.dec, hi.show)
    return (lo, hi) if a.dec <= b.dec else (hi, lo)


def calc(op, a, b):
    """The result, or None if the runtime must refuse it"""
    if op in '+-':
        a, b = align(a, b)
        r = Num(a.v + b.v if op == '+' else a.v - b.v, a.dec, max(a.show, b.show))
    elif op == '*':
        v, dec = a.v * b.v, a.dec + b.dec
        m = abs(scaled(v, dec))
        last = 0
        while m > MAX or dec > 6:
            if not dec:
                return None
            m, last, dec = m // 10, m % 10, dec - 1
        m += last >= 5
        r = Num(Dec(m).scaleb(-dec) * (-1 if v < 0 else 1), dec, min(a.show + b.show, dec))
    elif op == '/':
        if not b.v:
            return None
        x, y = abs(scaled(a.v, a.dec)), abs(scaled(b.v, b.dec))
        q, rest, dec = x // y, x % y, a.dec - b.dec
        while dec < 6 and (rest or dec < 2):
            if q >= 214748364:
                if dec >= 0:
                    break
                return None
            q, rest, dec = q * 10 + rest * 10 // y, rest * 10 % y, dec + 1
        q += rest * 2 >= y
        r = Num(Dec(q).scaleb(-dec) * (-1 if (a.v < 0) != (b.v < 0) else 1), dec, max(a.show, b.show, 2))
    else:
        a, b = align(a, b)
        if not b.v:
            return None
        x, y = scaled(a.v, a.dec), scaled(b.v, b.dec)
        m = abs(x) % abs(y)
        r = Num(Dec(-m if x < 0 else m).scaleb(-a.dec), a.dec, max(a.show, b.show))
    return r if abs(scaled(r.v, r.dec)) <= MAX else None


def number(rng):
    dec = rng.choice((0, 0, 0, 1, 2, 2, 3, 4))
    m = rng.randrange(10 ** rng.choice((1, 2, 3, 4, 5, 6, 8, 9)))
    v = Dec(m).scaleb(-dec)
    if rng.random() < .4:
        v = -v
    return Num(v, dec, dec)


def show(r):
    v = rnd(r.v, r.show) if r.dec > r.show else r.v
    s = '%.*f' % (r.show, v)
    return s


def dates(rng, n):
    """Lines that calculate with dates, and what they must print"""
    out = []
    first, days = datetime.date(1801, 1, 1), 145000
    def text(d):
        return d.strftime('%d/%m/%Y') if d.year >= 1000 else ''
    while len(out) < n:
        a, b = (first + datetime.timedelta(rng.randrange(days)) for _ in 'ab')
        k = rng.choice((1, 3, 30, 60, 400, 9999, 32767))
        k = rng.randint(-k, k)
        ca, cb = ('CTOD("%s")' % text(d) for d in (a, b))
        what = rng.randrange(6)
        if what == 0:
            c = a + datetime.timedelta(k)
            out.append(('%s + (%d)' % (ca, k), text(c)))
        elif what == 1:
            out.append(('%s - (%d)' % (ca, k), text(a - datetime.timedelta(k))))
        elif what == 2:
            out.append(('%s - %s' % (ca, cb), str((a - b).days)))
        elif what == 3:
            out.append(('DOW(%s)' % ca, str(a.isoweekday() % 7 + 1)))
        elif what == 4:
            out.append(('YEAR(%s) * 10000 + MONTH(%s) * 100 + DAY(%s)' % (ca, ca, ca), a.strftime('%Y%m%d')))
        else:                                           # typed: right or wrong
            d, m, y = rng.randint(0, 32), rng.randint(0, 13), rng.choice((1900, 2000, 2024, 2026, 2100, a.year))
            if rng.random() < .3:
                d, m = rng.randint(28, 30), 2
            short = 1930 <= y < 2030 and rng.random() < .5
            typed = rng.choice(('%d/%d/', '%02d.%02d.', '%02d-%d-')) % (d, m) + ('%02d' % (y % 100) if short else str(y))
            try:
                want = text(datetime.date(y, m, d))
            except ValueError:
                want = '/  /'
            out.append(('CTOD("%s")' % typed, want))
    return [('? ' + t, (t, w)) for t, w in out]


def main():
    rounds = int(sys.argv[1]) if len(sys.argv) > 1 else 5
    rng = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 64)
    bad = total = 0
    for n in range(rounds):
        lines, want = [], []
        for line, w in dates(rng, 36):
            lines.append(line)
            want.append(w)
        # Arrays: sort some numbers or texts, and find one of them
        for name in 'xy':
            if name == 'x':
                values = [rng.choice(('', '-')) + '%.*f' % (rng.randrange(3), rng.random() * 10 ** rng.randrange(6)) for _ in range(rng.randint(1, 14))]
                order = sorted(values, key=Dec)
            else:
                values = ['"%s"' % ''.join(rng.choice('abAB z') for _ in range(rng.randrange(5))).rstrip() for _ in range(rng.randint(1, 14))]
                order = sorted(values, key=lambda v: v.strip('"').ljust(9, '\0'))
            lines.append('DECLARE %s[%d]' % (name, len(values)))
            lines += ['%s[%d] = %s' % (name, i + 1, v if v[0] != '-' else '(%s)' % v) for i, v in enumerate(values)]
            find = rng.choice(values)
            lines.append('? ASCAN(%s, %s) > 0' % (name, find))
            want.append(('ASCAN %s in %s' % (find, values), '.T.'))
            lines.append('ASORT(%s)' % name)
            for i, v in enumerate(order):
                lines.append('? %s[%d] == %s' % (name, i + 1, v))
                want.append(('element %d of %s' % (i + 1, order), '.T.'))
        while len([l for l in lines if l[0] == '?']) < 170:
            a, b, op = number(rng), number(rng), rng.choice('+-*/%<=>')
            text = '%s %s %s' % (a.v, op, b.v if b.v >= 0 else '(%s)' % b.v)
            if op in '<=>':
                x, y = align(a, b)
                r = {'<': x.v < y.v, '=': x.v == y.v, '>': x.v > y.v}[op]
                lines.append('? ' + text)
                want.append((text, '.T.' if r else '.F.'))
                continue
            r = calc(op, a, b)
            if r is None:
                continue
            lines.append('? ' + text)
            want.append((text, show(r)))
        text, raw = run.run_pcode('random%d' % n, ketch.Compiler('\n'.join(lines)).compile(), '-dTEXT_ONLY', disk=[('empty', b'')])
        if not raw.startswith('back to BASIC'):
            sys.exit(text[-500:] + raw)
        got = [l.strip() for l in text.strip('\n').split('\n')]
        for (t, w), g in zip(want, got + ['nothing'] * len(want)):
            total += 1
            same = g == w or (w[0] in '-0123456789' and '/' not in w and g.lstrip('-') == w.lstrip('-') and Dec(w) == 0)
            if not same:
                bad += 1
                if bad <= 20:
                    print('%s gave %s, should be %s' % (t, g, w))
    print('%d random calculations, %d wrong' % (total, bad))
    return bad != 0


if __name__ == '__main__':
    sys.exit(main())

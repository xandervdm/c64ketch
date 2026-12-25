#!/usr/bin/env python3
"""makedbf.py - make a table for a Ketch program, and look at one.

    python3 tools/makedbf.py stock.dbf "code C 6, name C 24, stock N 5, price N 8 2, since D, active L"
    python3 tools/makedbf.py stock.dbf "..." stock.csv      also fill it, from a text file with commas
    python3 tools/makedbf.py stock.dbf                      show what is in it

A field: its name (at most 10 letters, digits and _), and its kind: C text with its length, N number with its width and
decimals (the point and a minus count for the width), D date, L yes or no. The .csv file: a line for each record, the
values in the order of the fields, separated by commas or semicolons; a text with a comma in it between "quotes".
A first line with the names of the fields is passed over. Dates: 25/12/2026 or 2026-12-25."""
import csv, datetime, os, re, struct, sys


def fields_of(text):
    out = []
    for f in text.split(','):
        p = f.upper().split()
        if len(p) < 2 or not re.fullmatch(r'[A-Z][A-Z0-9_]{0,9}', p[0]) or p[1] not in 'CNDL' or len(p) > 4:
            sys.exit('not a field: ' + f.strip())
        if any(p[0] == o[0] for o in out):
            sys.exit('twice the same name: ' + p[0])
        size, dec = {'D': 8, 'L': 1}.get(p[1], 0), 0
        try:
            if p[1] in 'CN':
                size = int(p[2])
                dec = int(p[3]) if p[1] == 'N' and len(p) > 3 else 0
        except (IndexError, ValueError):
            sys.exit('how long is it? ' + f.strip())
        if not 1 <= size <= (254 if p[1] == 'C' else 10) or dec > 6 or (dec and dec + 2 > size):
            sys.exit('not a good length: ' + f.strip() + (' (numbers: at most 10 wide, 6 decimals)' if p[1] == 'N' else ''))
        out.append((p[0], p[1], size, dec))
    if len(out) > 32 or 1 + sum(f[2] for f in out) > 512:
        sys.exit('too big: at most 32 fields and 512 characters a record')
    return out


def value(text, field, where):
    name, kind, size, dec = field
    text = text.strip()
    if kind == 'C':
        data = text.encode('cp437', 'replace')
        if len(data) > size:
            print('%s: %s is cut off: %s' % (where, name, text))
        return data[:size].ljust(size)
    if not text:
        return b' ' * size
    if kind == 'N':
        try:
            data = '%.*f' % (dec, float(text))
        except ValueError:
            sys.exit('%s: %s is not a number: %s' % (where, name, text))
        if len(data) > size:
            sys.exit('%s: %s does not fit: %s' % (where, name, text))
        return data.rjust(size).encode()
    if kind == 'D':
        for form in '%d/%m/%Y', '%Y-%m-%d', '%d.%m.%Y', '%d-%m-%Y':
            try:
                return datetime.datetime.strptime(text, form).strftime('%Y%m%d').encode()
            except ValueError:
                pass
        sys.exit('%s: %s is not a date: %s' % (where, name, text))
    return b'T' if text.upper()[:1] in ('T', 'Y', '1') else b'F'


def make(fields, rows):
    now = datetime.date.today()
    head = struct.pack('<4BIHH20x', 3, now.year - 1900, now.month, now.day, len(rows), 33 + 32 * len(fields), 1 + sum(f[2] for f in fields))
    for name, kind, size, dec in fields:
        head += name.encode().ljust(11, b'\0') + kind.encode() + bytes(4) + bytes((size, dec)) + bytes(14)
    return head + b'\r' + b''.join(b' ' + r for r in rows) + b'\x1a'


def show(data):
    count, start, size = struct.unpack('<IHH', data[4:12])
    fields, at = [], 32
    while data[at] != 13:
        fields.append((data[at:at + 11].split(b'\0')[0].decode(), chr(data[at + 11]), data[at + 16], data[at + 17]))
        at += 32
    print('%d records of %d characters' % (count, size))
    for f in fields:
        print('    %-10s %s %s' % (f[0], f[1], '' if f[1] in 'DL' else '%d %d' % f[2:] if f[3] else f[2]))
    for i in range(count):
        r = data[start + i * size:][:size].decode('cp437')
        at, out = 1, []
        for f in fields:
            out.append(r[at:at + f[2]])
            at += f[2]
        print(r[0] + ' | '.join(out))


def main(args):
    if len(args) == 1 and os.path.exists(args[0]):
        return show(open(args[0], 'rb').read())
    if len(args) not in (2, 3):
        sys.exit(__doc__)
    fields, rows = fields_of(args[1]), []
    if os.path.exists(args[0]):
        sys.exit(args[0] + ' is there already: rename it first')
    if len(args) == 3:
        text = open(args[2], encoding='utf-8-sig').read()
        first = text.split('\n')[0]
        for n, line in enumerate(csv.reader(text.splitlines(), delimiter=';' if first.count(';') > first.count(',') else ','), 1):
            if not ''.join(line).strip() or (n == 1 and [x.strip().upper() for x in line] == [f[0] for f in fields]):
                continue
            if len(line) != len(fields):
                sys.exit('line %d: %d values for %d fields' % (n, len(line), len(fields)))
            rows.append(b''.join(value(v, f, 'line %d' % n) for v, f in zip(line, fields)))
    open(args[0], 'wb').write(make(fields, rows))
    print('%s: %d fields, %d records' % (args[0], len(fields), len(rows)))


if __name__ == '__main__':
    main(sys.argv[1:])

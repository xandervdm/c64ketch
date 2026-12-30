#!/usr/bin/env python3
"""files.py - text files between a disk of Ketch and the PC or Mac. ./build.sh files does the same.

    python3 tools/files.py shop                      copies all .CSV, .TXT and .PRN files of build/shop.d64 to build/files/shop
    python3 tools/files.py shop prices.csv ...       puts these on the disk; one with the same name is replaced
    python3 tools/files.py disks/shop.d64 ...        ... of another disk

It also translates them. On the disk the letters are those of DOS (code page 437), and commas stand between the fields. On the PC
it is UTF-8, so a spreadsheet shows the accents right without asking. A file for the disk can also have semicolons or tabs, as
spreadsheets write them in many countries. Close VICE first: it writes a disk only when it stops."""
import csv, io, os, re, subprocess, sys, unicodedata
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import disk

TEXT = re.compile(r'\.(CSV|TXT|PRN)$', re.I)
OTHER = {'\u2018': "'", '\u2019': "'", '\u201c': '"', '\u201d': '"', '\u2013': '-', '\u2014': '-', '\u2026': '...', '\u20ac': 'EUR', '\xa0': ' '}


def to_pc(name, data):
    """The contents of a file of the disk, for the PC"""
    data = data.split(b'\x1a')[0]
    try:
        text = data.decode('utf-8')                     # what was printed to a file is UTF-8 already
    except UnicodeDecodeError:
        text = data.decode('cp437')
    # (with the mark in front, Excel knows that it is UTF-8)
    return text.encode('utf-8-sig' if name.upper().endswith('.CSV') else 'utf-8')


def letter(c):
    """A character as code page 437 has it: without its accent if it must"""
    for t in c, OTHER.get(c, ''), unicodedata.normalize('NFKD', c)[0]:
        try:
            if t:
                return t.encode('cp437')
        except UnicodeEncodeError:
            pass
    return b'?'


def to_disk(name, data):
    """The contents of a file of the PC, for the disk"""
    if not TEXT.search(name):
        return data
    for code in 'utf-8-sig', 'cp1252', 'latin1':
        try:
            text = data.decode(code)
            break
        except UnicodeDecodeError:
            pass
    if name.upper().endswith('.CSV'):
        first = next((l for l in text.splitlines() if l.strip()), '')
        mark = max(',;\t', key=first.count)
        out = io.StringIO(newline='')                   # (also with commas: a letter can become a quote)
        plain = lambda v: b''.join(map(letter, ' '.join(v.splitlines()))).decode('cp437')
        csv.writer(out, lineterminator='\r\n').writerows([plain(v) for v in r] for r in csv.reader(io.StringIO(text, newline=''), delimiter=mark))
        text = out.getvalue()
    return b''.join(map(letter, '\r\n'.join(text.splitlines()) + '\r\n')) + b'\x1a'


def short(path):
    """A name for the disk: 16 characters at most, the ending included"""
    base, end = os.path.splitext(os.path.basename(path).upper())
    base = b''.join(map(letter, base)).decode('cp437')
    return re.sub(r'[^A-Z0-9_-]', '_', base)[:16 - len(end)] + end


def vice_runs():
    try:
        return subprocess.run(['pgrep', '-x', 'x64sc'], capture_output=True).returncode == 0
    except OSError:
        return False


def main(args):
    if not args or args[0].startswith('-'):
        sys.exit(__doc__)
    path = args[0] if args[0].lower().endswith('.d64') else os.path.join(ROOT, 'build', args[0] + '.d64')
    if not os.path.exists(path) and os.path.exists(os.path.join(ROOT, 'disks', os.path.basename(path))):
        path = os.path.join(ROOT, 'disks', os.path.basename(path))      # (in the zip of a release)
    if not os.path.exists(path):
        sys.exit('there is no disk ' + path)
    if vice_runs():
        sys.exit('VICE is still open. Close it first: it writes the disk when it stops.')
    there = disk.contents(open(path, 'rb').read())
    if not args[1:]:
        to = os.path.join(ROOT, 'build', 'files', os.path.splitext(os.path.basename(path))[0])
        names = [n for n in there if TEXT.search(n)]
        if not names:
            sys.exit('there are no .CSV, .TXT or .PRN files on this disk')
        os.makedirs(to, exist_ok=True)
        for n in names:
            with open(os.path.join(to, re.sub(r'[/\\:]', '_', n.lower())), 'wb') as f:
                f.write(to_pc(n, there[n]))
        print('%s\nare in %s' % ('\n'.join('    ' + n.lower() for n in names), to))
        return
    for f in args[1:]:
        if not os.path.exists(f):
            sys.exit('there is no file ' + f)
        name = short(f)
        if re.search(r'\.K[PLR]$|^KETCH\.', name) or '.' not in name:
            sys.exit('%s: that is no name for a file of yours' % name)
        there[name] = to_disk(name, open(f, 'rb').read())
        print('%s goes on the disk as %s' % (f, name))
    data = disk.image(list(there.items()))              # (stops here if it doesn't fit; then the disk is as it was)
    with open(path + '.new', 'wb') as f:
        f.write(data)
    os.replace(path + '.new', path)


if __name__ == '__main__':
    main(sys.argv[1:])

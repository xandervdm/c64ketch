#!/usr/bin/env python3
"""manual.py - is what the documents say right? docs/MANUAL.md, TUTORIAL.md, REFERENCE.md, CARGO.md, CLIPPER.md and others

    python3 tests/manual.py             -w writes what the programs print into the documents: read it afterwards!

Every ```ketch block must compile. If an ```output block follows, the program is run and must print that. The functions in
the last table of the manual with "is" in their example are calculated too, and every function and statement must be in the
manual and in the reference. A block that begins with "* file: name.prg" is a file that later programs in the same document can call.
Those of the tutorial must be the same as in samples/tutorial; its finished program is played with keys, for the ```screen blocks."""
import os, re, sys
import run, screen
import ketch
from session_tools import files as disk_files, table

DOCS = os.path.join(run.ROOT, 'docs')
W = '-w' in sys.argv
read = lambda *p: open(os.path.join(run.ROOT, *p), 'rb').read()
disk = [(n, read('samples', n)) for n in ('customer.dbf', 'orders.dbf')] + [('stock.dbf', read('samples/tutorial/stock.dbf'))]
bad = ran = compiled = 0


def wrong(text):
    global bad
    bad += 1
    print(text)


def go(source, find=lambda name: None):
    c = ketch.Compiler(source, find)
    out, how = run.run_pcode('manual', c.compile(), '-dTEXT_ONLY', disk=disk, parts=c.parts)
    if not how.startswith('back'):
        out += how
    out = ''.join(bytes([ord(c)]).decode('cp437') if 128 <= ord(c) < 256 else c for c in out)      # the characters of the PC
    lines = out.replace('\nPress a key', '').strip('\n').split('\n')
    return '\n'.join(l.rstrip() for l in lines)


def play():
    """The program of the tutorial. Returns the screens for it"""
    path = os.path.join(run.ROOT, 'samples/tutorial/stock.prg')
    c = ketch.Compiler(open(path, encoding='utf-8').read(), ketch.finder(path), 'stock')
    keys = ('{SNAP}s{SNAP} nanc01{RET}{SNAP}buo01{RET}Buoy orange{RET}4{RET}6{RET}38.5{RET}'
            'cbuo{RET}{RET}5{RET}{RET}{RET}{RET}cqqq{RET} o{SNAP}yl ')
    p = c.compile()
    text, how = run.run_pcode('tutorial', p, keys=keys, disk=disk, parts=c.parts, more=('-noprinter',))
    if not how.startswith('back'):
        wrong('the program of the tutorial: ' + how)
    shots = [screen.text(open(os.path.join(run.OUT, 'tutorial.%d' % i), 'rb').read()) for i in range(1, 5)]
    d = disk_files(os.path.join(run.OUT, 'tutorial.d64'))
    new = table(d['STOCK.DBF'])
    if len(new) != 13 or new[12]['CODE'] != 'BUO01 ' or new[12]['STOCK'].strip() != '5' or new[12]['PRICE'].strip() != '38.50':
        wrong('the tutorial did not save its article: %s' % new[-1])
    paper = d.get('ORDERS.PRN', b'').decode()
    if not all(n in paper for n in ('Compass', 'Buoy orange', '18/12/2026', '5 articles')) or 'Anchor' in paper:
        wrong('the order list of the tutorial: ' + paper)
    return ['\n'.join(l.rstrip() for l in s.replace('\u2588', ' ').strip('\n').rstrip().split('\n')) for s in shots]


def check(name, screens=()):
    path = os.path.join(DOCS, name)
    text = open(path, encoding='utf-8').read()
    files = {}

    def example(m):
        global ran, compiled
        source, want = m[1], m[3]
        where = '%s line %d' % (name, text[:m.start()].count('\n') + 2)
        f = re.match(r'\* file: (\w+)\.prg\n', source)
        find = lambda n: files.get(n)
        if f:
            files[f[1].upper()] = source
            if name == 'TUTORIAL.md':
                if source.split('\n', 1)[1] != read('samples/tutorial', f[1] + '.prg').decode():
                    wrong(where + ': not the same as in samples/tutorial')
                return m[0]                             # (play() compiles them)
        try:
            ketch.Compiler(source, find).compile()
            compiled += 1
            if want is None:
                return m[0]
            ran += 1
            got = go(source, find)
        except ketch.Error as e:
            wrong('%s: %s' % (where, e))
            return m[0]
        if got != want.rstrip('\n') and not W:
            wrong('%s prints\n%s' % (where, got))
        return '```ketch\n%s```\n```output\n%s\n```' % (source, got)

    def picture(m):
        s = screens[int(m[1]) - 1]
        if m[2].rstrip('\n') != s and not W:
            wrong('%s: screen %s is now\n%s' % (name, m[1], s))
        return '```screen %s\n%s\n```' % (m[1], s)

    new = re.sub(r'```ketch\n(.*?)```(\n```output\n(.*?)```)?', example, text, flags=re.S)
    new = re.sub(r'```screen (\d)\n(.*?)```', picture, new, flags=re.S)
    if W and new != text:
        open(path, 'w', encoding='utf-8').write(new)
    return new


manual = check('MANUAL.md')
reference = check('REFERENCE.md')
check('TUTORIAL.md', play())
for d in 'DEVELOPING.md', 'COMPARE.md', 'CARGO.md', 'CLIPPER.md', '../README.md':
    if os.path.exists(os.path.join(DOCS, d)):
        check(d)

functions = manual[re.search(r'^## \d+ All functions', manual, re.M).start():]
statements = manual[re.search(r'^## \d+ All statements', manual, re.M).start():-len(functions)]
claims = re.findall(r'\| `([^`]+)` is ([^|]+?) \|', functions)
got = go('n = 1\n' + ''.join('? %s == %s\n' % c for c in claims)).split()
for c, g in zip(claims, got):
    if g != '.T.':
        wrong('%s is not %s' % c)
if len(got) != len(claims):
    wrong('not all functions could be tried: %s' % got[-9:])
for f in list(ketch.FUNCTIONS) + list(ketch.LIBRARY) + ['LEFT', 'RIGHT', 'MOD', 'ALLTRIM', 'IIF', 'WAITSCREEN', 'ISCOLOR', 'INDEXEXT', 'SCROLL', 'SAVESCREEN', 'RESTSCREEN', 'ALIAS', 'INDEXKEY']:
    if f[0] not in '(_':
        if '`%s(' % f not in functions:
            wrong('not in the manual: %s()' % f)
        if '\n### %s(' % f not in reference:
            wrong('not in the reference: %s()' % f)
heads = '\n'.join(re.findall(r'^### .*|^    .*', reference, re.M))
for k in set(ketch.KEYWORDS) - set(ketch.LATER) - {'GOTO', 'STORE', 'ENDSEQUENCE'}:
    if not re.search(r'\b%s\b' % k, statements):
        wrong('not in the manual: %s' % k)
    if not re.search(r'\b%s\b' % k, heads):
        wrong('not in the reference: %s' % k)
# The pieces of Cargo Cove in CARGO.md must be in its source, and SAMPLES.md must name every sample
bare = lambda t: '\n'.join(l.strip() for l in t.strip().split('\n'))
for name, piece in re.findall(r'```part (\S+)\n(.*?)```', open(os.path.join(DOCS, 'CARGO.md'), encoding='utf-8').read(), re.S):
    if bare(piece) not in bare(read('samples/cargo', name).decode()):
        wrong('CARGO.md: this is not in %s any more:\n%s' % (name, piece))
samples = open(os.path.join(DOCS, 'SAMPLES.md'), encoding='utf-8').read()
for n in sorted(os.listdir(os.path.join(run.ROOT, 'samples'))):
    if n.endswith('.prg') and '`%s`' % n not in samples or os.path.isdir(os.path.join(run.ROOT, 'samples', n)) and '`samples/%s`' % n not in samples:
        wrong('not in SAMPLES.md: ' + n)
for n in re.findall(r'`(\w+/\w+\.prg)`', samples):
    if not any(os.path.exists(os.path.join(run.ROOT, d, n)) for d in ('samples', '')):
        wrong('SAMPLES.md: there is no ' + n)
for d in 'MANUAL.md', 'REFERENCE.md', 'TUTORIAL.md', 'DEVELOPING.md', 'COMPARE.md', 'CARGO.md', 'SAMPLES.md', 'CLIPPER.md', 'SHOP.md':        # links inside a document
    t = open(os.path.join(DOCS, d), encoding='utf-8').read()
    plain = re.sub(r'```.*?```', '', t, flags=re.S)
    slug = lambda h: re.sub(r'[^a-z0-9 _-]', '', h.strip().lower()).replace(' ', '-')      # as GitHub does it
    there = {slug(h) for h in re.findall(r'^#+ (.*)', plain, re.M)}
    for l in re.findall(r'\]\(#([^)]+)\)', plain):
        if l not in there:
            wrong('%s: a link to %s, which is not there' % (d, l))
print('documents: %d examples compiled, %d run, %d functions tried, %s' % (compiled, ran, len(claims), '%d FAILED' % bad if bad else 'all right'))
sys.exit(bad != 0)

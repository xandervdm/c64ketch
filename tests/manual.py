#!/usr/bin/env python3
"""manual.py - are the examples in docs/MANUAL.md right?

    python3 tests/manual.py             -w writes what the programs print into the manual: read it afterwards!

Every ```ketch block must compile. If an ```output block follows, the program is run and must print that. The functions in
the last table with "is" in their example are calculated too, and every function and statement must be in the manual.
A block that begins with "* file: name.prg" is a file that later programs can call."""
import os, re, sys
import run
import ketch

PATH = os.path.join(run.ROOT, 'docs/MANUAL.md')
text = open(PATH, encoding='utf-8').read()
disk = [(n, open(os.path.join(run.ROOT, 'samples', n), 'rb').read()) for n in ('customer.dbf', 'orders.dbf')]
files, bad, ran, compiled = {}, 0, 0, 0
find = lambda name: files.get(name)


def go(source):
    c = ketch.Compiler(source, find)
    out, how = run.run_pcode('manual', c.compile(), '-dTEXT_ONLY', disk=disk, parts=c.parts)
    if not how.startswith('back'):
        out += how
    lines = out.replace('\nPress a key', '').strip('\n').split('\n')
    return '\n'.join(l.rstrip() for l in lines).replace('\u00a0', ' ')


def example(m):
    global bad, ran, compiled
    source, want = m[1], m[3]
    where = 'line %d' % (text[:m.start()].count('\n') + 2)
    f = re.match(r'\* file: (\w+)\.prg\n', source)
    try:
        ketch.Compiler(source, find).compile()
        compiled += 1
        if f:
            files[f[1].upper()] = source
        if want is None:
            return m[0]
        ran += 1
        got = go(source)
    except ketch.Error as e:
        bad += 1
        print('%s: %s' % (where, e))
        return m[0]
    if got != want.rstrip('\n') and '-w' not in sys.argv:
        bad += 1
        print('%s prints\n%s' % (where, got))
    return '```ketch\n%s```\n```output\n%s\n```' % (source, got)


new = re.sub(r'```ketch\n(.*?)```(\n```output\n(.*?)```)?', example, text, flags=re.S)
if '-w' in sys.argv:
    open(PATH, 'w', encoding='utf-8').write(new)

table = text[text.index('## 14 All functions'):]
claims = re.findall(r'\| `([^`]+)` is ([^|]+?) \|', table)
source = ''.join('? %s == %s\n' % (a, b if b[0] == '"' or b[0] in '-.0123456789' else '"?"') for a, b in claims)
got = go('n = 1\n' + source).split()
for c, g in zip(claims, got):
    if g != '.T.':
        bad += 1
        print('%s is not %s' % c)
bad += len(got) != len(claims)
for f in ketch.FUNCTIONS:
    if f[0] != '(' and '`%s(' % f not in table:
        bad += 1
        print('not in the manual: %s()' % f)
part = text[text.index('## 13 All'):text.index('## 14 All')]
for k in set(ketch.KEYWORDS) - set(ketch.LATER) - {'GOTO', 'STORE'}:
    if not re.search(r'\b%s\b' % k, part):
        bad += 1
        print('not in the manual: %s' % k)
print('manual: %d examples compiled, %d run, %d functions tried, %s' % (compiled, ran, len(claims), '%d FAILED' % bad if bad else 'all right'))
sys.exit(bad != 0)

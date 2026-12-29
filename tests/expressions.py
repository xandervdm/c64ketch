#!/usr/bin/env python3
"""expressions.py - a condition or a calculation in a macro is translated on the C64 (compiler/library/_scan.prg and _transl.prg). Does it give the
same as the compiler on the PC? Random expressions, each calculated in both ways in the simulator; and some that are wrong."""
import random, re, sys
import run
import ketch

random.seed(int(sys.argv[1]) if len(sys.argv) > 1 else 1987)
pick = random.choice
orders = [('orders.dbf', open(run.ROOT + '/samples/orders.dbf', 'rb').read())]


def number(d):
    if d < 1 or random.random() < .2:
        return pick(['1', '2', '7', '12', '250', '1000', '0.5', '12.25', 'amount', 'number', 'n', 'a[2]', 'M->n', 'orders->number', 'a[1 + 2]', 'LEN(name)'])
    x, y = number(d - 1), number(d - 1)
    return pick([lambda: '%s + %s' % (x, y), lambda: '%s - %s' % (x, y), lambda: '(%s + %s) * 2' % (x, y), lambda: '-' + x if x[0] != '-' else x, lambda: '%s * 3 - %s' % (x, y),
                 lambda: 'MAX(%s, %s)' % (x, y), lambda: 'INT(%s) %% 7' % x, lambda: 'MOD(INT(%s), 5)' % x, lambda: 'Twice(%s)' % x, lambda: 'IIF(%s, %s, %s)' % (logic(d - 1), x, y),
                 lambda: 'LEN(%s)' % text(d - 1), lambda: 'VAL(SUBSTR("a12", 2))', lambda: 'day - CTOD("01/01/2026")'])()


def text(d):
    if d < 1 or random.random() < .3:
        return pick(['name', '"Smith"', "'it is \"so\"'", '[x]', 't', 'orders->name', '""', 'TRIM(name)'])
    x, y = text(d - 1), text(d - 1)
    return pick([lambda: '%s + %s' % (x, y), lambda: 'UPPER(%s)' % x, lambda: 'LEFT(%s, 3)' % x, lambda: 'RIGHT(%s, 2)' % x, lambda: 'ALLTRIM(%s)' % x, lambda: 'SUBSTR(%s, 2, 3)' % x,
                 lambda: 'STR(%s, 10, 2)' % number(d - 1), lambda: 'IIF(%s, %s, %s)' % (logic(d - 1), x, y), lambda: 'DTOC(day + 3)', lambda: 'REPL("ab", 2)'])()


def logic(d):
    if d < 1 or random.random() < .2:
        return pick(['paid', '.T.', '.F.', 'EOF()', 'amount > 100', 'name = "Sm"', '"m" $ name', 'day > CTOD("01/06/2026")'])
    x, y = logic(d - 1), logic(d - 1)
    return pick([lambda: '%s .AND. %s' % (x, y), lambda: '%s .OR. %s' % (x, y), lambda: '.NOT. (%s)' % x, lambda: '!%s .or. (%s)' % (pick(['paid', '.T.']), y),
                 lambda: '%s %s %s' % (number(d - 1), pick(['=', '<', '>', '<=', '>=', '<>', '#', '!=']), number(d - 1)),
                 lambda: '%s %s %s' % (text(d - 1), pick(['=', '==', '<>', '$', '<']), text(d - 1)), lambda: 'EMPTY(%s)' % text(d - 1)])()


bad = done = 0
for k in range(5):
    wanted = []
    while len(wanted) < 11:
        e = pick([number, text, logic])(pick([1, 2, 2, 3]))
        if len(e) < 90 and not ('"' in e and "'" in e and '[' in e):
            wanted.append(e)
    # (a text in the program with all three signs in it can't be written: so in pieces)
    quote = lambda e: ' + '.join('"%s"' % p if '"' not in p else "'%s'" % p for p in re.findall(r'"+|[^"]+', e))
    lines = ['USE orders', 'n = 3.5', 't = "some text"', 'DECLARE a[3]', 'AFILL(a, 4)', 'a[3] = -2.25', 'GO %d' % random.randint(1, 24)]
    for i, e in enumerate(wanted):
        lines += ['? "%d:"' % i, 'x = ' + e, 'f = ' + quote(e), 'y = &f', '?? IIF(VALTYPE(x) == VALTYPE(y), IIF(VALTYPE(x) = "C", x == y, x = y), .F.), TYPE(f) == %s' % ('"UI"' if 'Twice' in e else 'VALTYPE(x)')]
    c = ketch.Compiler('\n'.join(lines) + '\nFUNCTION Twice(x)\nRETURN x * 2\n')
    out, how = run.run_pcode('expr%d' % k, c.compile(), '-dTEXT_ONLY', disk=orders, parts=c.parts)
    for i, e in enumerate(wanted):
        done += 1
        if not re.search(r'^%d:\.T\. \.T\.' % i, out, re.M):
            bad += 1
            print('not the same: %s\n%s' % (e, re.findall(r'^%d:.*' % i, out, re.M) + [out[-150:]] * ('.' not in out[-9:])))

# These can't be calculated: TYPE() says so, and the program goes on
wrong = ['1 +', '+', '1 2', '(1', '1)', 'name name', 'LEFT(name)', 'STR()', 'Nosuch(1)', '1 = = 2', "'abc", 'a[1', '1 .AND 2', 'IIF(paid, 1)', '3, 4', 'amount * ', '& f', 'paid .AND. .OR. paid', ']', 'a[]']
c = ketch.Compiler('USE orders\nDECLARE a[2]\n' + ''.join('f = %s\n?? TYPE(f) + " "\n' % ('"%s"' % e) for e in wrong) + 'x = &f\n')
out, how = run.run_pcode('exprbad', c.compile(), '-dTEXT_ONLY', disk=orders, parts=c.parts)
got = out.split()[:len(wrong)]
for e, g in zip(wrong, got):
    done += 1
    if g != 'UE':
        bad += 1
        print('TYPE() of %s: %s' % (e, g))
if 'no such variable' not in out:
    bad += 1
    print('no error for &f with a wrong text:', out)
print('%d expressions in macros, %s' % (done, '%d FAILED' % bad if bad else 'all right'))
sys.exit(bad != 0)

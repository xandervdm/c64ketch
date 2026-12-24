#!/usr/bin/env python3
"""files.py [ROUNDS] [SEED] - programs whose procedures are files on the disk.

Makes random programs of procedures that call each other, keep texts of their own code in variables, and walk
through a table. Each runs twice: with all procedures in the program, and with all of them on the disk, where a lot of
variables take the memory, so that code must be thrown away and loaded again. Both must print the same."""
import concurrent.futures, os, random, sys
import run, shorten
import ketch

ROUNDS = int(sys.argv[1]) if len(sys.argv) > 1 else 24
SEED = int(sys.argv[2]) if len(sys.argv) > 2 else 1
table = shorten.first(open(os.path.join(run.ROOT, 'samples/customer.dbf'), 'rb').read(), 20)


def program(r):
    """(the main part, name -> procedure)"""
    n = r.randint(3, 7)
    procs, count = {}, 0

    def text():
        nonlocal count
        count += 1
        return '"%s%d"' % (r.choice(('red', 'green', '', 'a longer text ' * r.randint(1, 8))), count)

    def call(k):
        """A call of a later procedure"""
        k = r.randint(k + 1, n - 1)
        return 'F%d(%s, %s)' % (k, r.choice(('t', 'v', 'g%d' % r.randrange(4), text())), 'd - 1')
    for k in range(n):
        use = r.random() < .5
        b = ['FUNCTION F%d(t, d)' % k, 'LOCAL v := %s, i' % text(), 'STATIC s := %s, times := 0' % text(), 'times = times + 1']
        for _ in range(r.randint(3, 9)):
            c = r.random()
            if c < .25:
                b.append('g%d = %s' % (r.randrange(4), text()))
            elif c < .35:
                b.append('v = v + %s' % text())
                b.append('v = SUBSTR(v, 1, 60)')
            elif c < .45:
                b.append('? "%d", TRIM(v), g%d, t, s, times' % (k, r.randrange(4)))
            elif c < .55:
                b.append('s = %s' % r.choice(('v', 't', 'TRIM("cut   ")', text())))
            elif c < .8 and k < n - 1:
                b += ['IF d > 0', r.choice(('v = %s', '? %s', 'g1 = LTRIM(%s)')) % call(k), 'ENDIF']
            elif c < .85:
                b += ['IF d > 0', 'v = F%d(v, d - 1)' % r.randint(0, k), 'ENDIF']
            elif c < .92:
                b += ['FOR i = 1 TO 3', 'v = SUBSTR(v, 1, 30) + STR(i, 1)', *(['? %s' % call(k)] if k < n - 1 and r.random() < .5 else []), 'NEXT']
            elif use:
                b += r.choice((['LOCATE FOR RECNO() > d + 5 .AND. LEN(t) >= 0', '? FOUND(), RECNO()', 'CONTINUE', '? RECNO(), TRIM(lastname)'],
                               ['SET FILTER TO balance > %d' % r.choice((100, 1000)), 'GO TOP', '? RECNO()', 'SKIP 2', '? RECNO(), TRIM(city)'],
                               ['REPLACE city WITH %s FOR RECNO() < 4' % text(), 'GO 2', '? TRIM(city)'],
                               # (a function of another file for every record)
                               ['SET FILTER TO LEN(F%d("x", -1)) > %d .OR. RECNO() > 9' % (r.randrange(n), r.randint(0, 6)), 'GO TOP', '? RECNO()',
                                'SKIP 1', '? RECNO()', 'COUNT NEXT 3 TO i', 'SET FILTER TO', '? i'],
                               ['COMMIT', 'SET FILTER TO', 'COUNT FOR LEN(TRIM(city)) > 6 TO i', '? i']))
        b.append('? %s' % text() if r.random() < .3 else 'i = 1')
        b.append('* ' + 'x' * r.randint(0, 5))
        # Code that is only big
        b += ['IF d = -9', *(['? "%s"' % ('z' * r.randint(20, 250)) for _ in range(r.randint(0, 3))]), 'ENDIF']
        b.append('RETURN %s' % r.choice(('v', 't', text(), 's + "-"')))
        procs['F%d' % k] = b
    main = ['g0 = "g"', 'g1 = ""', 'g2 = "two"', 'g3 = "3"', 'USE customer'] + ['* BALLAST']
    for _ in range(r.randint(2, 5)):
        main.append('? F%d(%s, %d)' % (r.randrange(n), text(), r.randint(0, 2)))
        main.append('? g0, g1, g2, g3')
    main += ['? "end"', 'QUIT']
    return main, procs


def play(seed):
    r = random.Random(seed)
    main, procs = program(r)
    one = '\n'.join(main + [l for p in procs.values() for l in p])
    disk = [('customer.dbf', table)]
    try:
        text, end = run.run_pcode('files%d' % seed, ketch.Compiler(one).compile(), '-dTEXT_ONLY', disk=disk, more=('-max', '400'))
    except ketch.Error as e:
        return 'big', str(e)
    if 'Error' in text or not end.startswith('back'):
        return ('big', text[-200:]) if 'memory' in text or 'calls' in text else ('FAIL', text[-300:] + end)
    done = 0
    for full in range(26, -1, -1):                  # as many variables as just fit
        ballast = ['b%d = REPLICATE("b", 200)' % i for i in range(full)]
        i = main.index('* BALLAST')
        c = ketch.Compiler('\n'.join(main[:i] + ballast + main[i:]), lambda n: '\n'.join(procs[n]) if n in procs else None)
        again, end = run.run_pcode('files%d' % seed, c.compile(), '-dTEXT_ONLY', disk=disk, parts=c.parts,
                                   more=('-max', '3000') + (('-sd',) if seed % 2 else ('-1541',)))
        again = again[again.startswith('load') and again.index('\n'):]       # (what -1541 says)
        if 'out of memory' in again:
            continue
        if again.split() != text.split() or not end.startswith('back'):
            open(os.path.join(run.OUT, 'files%d.txt' % seed), 'w').write(one + '\n\n' + text + '\n\n==== disk, ballast %d\n' % full + again + end)
            return 'FAIL', 'ballast %d: see build/test/files%d.txt: %s' % (full, seed, end)
        done += 1
        if done == 3:
            break
    return ('ok', '') if done else ('big', '')


if __name__ == '__main__':
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as ex:
        seeds = range(SEED, SEED + ROUNDS)
        out = list(ex.map(play, seeds))
    bad = [(s, t) for s, (how, t) in zip(seeds, out) if how == 'FAIL']
    for s, t in bad:
        print('FAIL', s, t)
    big = sum(how == 'big' for how, _ in out)
    print('%d random programs with files, %s%s' % (ROUNDS - big, '%d WRONG' % len(bad) if bad else 'all right', ', %d too big' % big if big else ''))
    sys.exit(bool(bad))

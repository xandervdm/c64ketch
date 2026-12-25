#!/usr/bin/env python3
"""areas.py [rounds] [seed] - several tables at the same time.

Takes the random programs of indexes.py for two or three tables and mixes their steps, with SELECT in between and a look at
the other table with ->. Variables fill the memory, so that the tables must share what is left."""
import concurrent.futures, os, random, sys
import run, ketch
from indexes import script, check_disk, files_left
from session_tools import files


def one(seed):
    rng = random.Random(seed)
    k = rng.choice((2, 2, 2, 3))
    names = ['tab%d' % (i + 1) for i in range(k)]
    fs = [rng.randrange(3) for _ in names]
    # (two big ones don't fit)
    counts = [rng.randrange(3, rng.choice((15, 30, 60))) for _ in names]
    if k == 2 and rng.random() < .3:
        counts[rng.randrange(2)] = rng.randrange(201, 260)
    made = [script(rng, f, n, 36 // k, name) for f, n, name in zip(fs, counts, names)]
    src, want, at, now = ['f1 = "x"', '* BALLAST'], [], [0] * k, [None] * k
    for i, m in enumerate(made):
        src += ['SELECT %d' % (i + 1)] + m[1]
        now[i] = m[4]
    here = k - 1
    while any(a < len(m[2]) for a, m in zip(at, made)):
        i = rng.choice([i for i in range(k) if at[i] < len(made[i][2])])
        if i != here:
            src.append('SELECT ' + rng.choice((names[i], str(i + 1), 'ABC'[i], '(%d + 0)' % (i + 1))))
            here = i
        lines, w, name, soft = made[i][2][at[i]]
        src += ['SET SOFTSEEK ' + ('ON' if soft else 'OFF')] + lines
        want.append(w)
        at[i] += 1
        now[i] = name
        if rng.random() < .5:
            j = rng.randrange(k)
            src.append('? "->", %s->name, SELECT()' % names[j])
            want.append(' '.join(('-> %s %d' % (now[j], here + 1)).split()))
        if rng.random() < .1:
            src.append('? f1, ' + rng.choice(('M->f1', 'f1')))
            want.append('x x')
    if rng.random() < .3:                               # one closed before the others
        src += ['SELECT %d' % rng.randrange(1, k + 1), 'USE']
    err = ''
    for full in range(20, -1, -1):
        b = ['v%d = REPLICATE("v", 200)' % i for i in range(full)]
        i = src.index('* BALLAST')
        name = 'areas%d' % seed
        c = ketch.Compiler('\n'.join(src[:i] + b + src[i:]))
        try:
            p = c.compile()
            text, how = run.run_pcode(name, p, '-dTEXT_ONLY', disk=[(n + '.dbf', m[0]) for n, m in zip(names, made)],
                                      more=('-max', '3000') + ((), ('-sd',), ('-folder',))[seed % 3])
        except ketch.Error as e:
            return 'big', str(e)
        if 'out of memory' in text:
            err = text[-100:]
            continue
        got = [' '.join(l.split()) for l in text.replace('Press a key', '').split('\n') if l.strip()]
        if got != want or not how.startswith('back to BASIC'):
            open(os.path.join(run.OUT, name + '.txt'), 'w').write('\n'.join(src))
            n = next((n for n, (g, w) in enumerate(zip(got + ['nothing'] * len(want), want)) if g != w), -1)
            prints = [j for j, l in enumerate(src) if l.startswith('?')]
            return 'bad', 'seed %d (%s records, %d variables), step %d: %s\n  gave   %s\n  wanted %s  (%s)' % (
                seed, counts, full, n, ' / '.join(src[max(0, prints[n] - 6):prints[n]]), (got + ['nothing'])[min(n, len(got))], want[n], how.strip())
        d = files(os.path.join(run.OUT, name + '.d64'))
        for n, m, f in zip(names, made, fs):
            bad = check_disk(d, n.upper(), m[3], f, seed)
            if bad:
                return 'bad', '%s: %s (%d variables, %s records)' % (n, bad, full, counts)
        bad = files_left(d, [n.upper() for n in names], seed)
        return ('bad', bad) if bad else ('ok', '')
    return 'big', err


if __name__ == '__main__':
    rounds = int(sys.argv[1]) if len(sys.argv) > 1 else 24
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 1
    run.build('-dTEXT_ONLY')
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as ex:
        out = list(ex.map(one, range(seed, seed + rounds)))
    for how, t in out:
        if how == 'bad':
            print(t)
    bad, big = (sum(h == x for h, _ in out) for x in ('bad', 'big'))
    print('%d random programs with more tables, %s%s' % (rounds - big, '%d WRONG' % bad if bad else 'all right', ', %d too big' % big if big else ''))
    sys.exit(bool(bad))

#!/usr/bin/env python3
"""session.py - whole programs with the 80 column screen, the keyboard and the disk, in the simulator.

    python3 tests/session.py [-v]       -v also shows the screens

The screens are read from the picture; the tables are read from the disk image afterwards."""
import os, sys
import run, screen
from session_tools import files, table
import ketch

ROOT = run.ROOT
V = '-v' in sys.argv
bad = checks = 0


def check(what, ok, more=''):
    global bad, checks
    checks += 1
    if not ok:
        bad += 1
        print('FAIL', what, more)


def play(name, source, keys, disk, end='back to BASIC', more=()):
    """Returns the screens at every {SNAP}, and the files on the disk afterwards"""
    p = ketch.Compiler(source).compile()
    for i in range(1, 20):                      # (none left from an earlier run; empty: not made)
        path = os.path.join(run.OUT, '%s.%d' % (name, i))
        if os.path.exists(path):
            open(path, 'wb').close()
    text, how = run.run_pcode(name, p, keys=keys, disk=disk, more=more)
    check(name + ' ends', how.startswith(end), how)
    shots = []
    for i in range(1, keys.count('{SNAP}') + 1):
        path = os.path.join(run.OUT, '%s.%d' % (name, i))
        if not os.path.exists(path) or not os.path.getsize(path):
            print(shots[-1] if shots else '', '\n', how)
            sys.exit('%s never came to {SNAP} %d' % (name, i))
        mem = open(path, 'rb').read()
        shots.append(screen.text(mem))
        if V:
            print('---- %s %d\n%s' % (name, i, shots[-1]))
    return shots, files(os.path.join(run.OUT, name + '.d64')) if disk else {}


sample = open(os.path.join(ROOT, 'samples/customer.dbf'), 'rb').read()
old = table(sample)
disk = [('customer.dbf', sample)]

# ---- The sample program: menu, form with VALID, saving ----
source = open(os.path.join(ROOT, 'samples/customer.prg')).read()
s, f = play('customer', source,
            '{SNAP}{RET}'                               # New customer
            '{RET}{SNAP}'                               # no name: VALID says no
            'Smith{RET}{SNAP}'                          # is there already
            '{CLR}Zeilstra{RET}Sneek{RET}'
            '-5{RET}{SNAP}1234.567{RET}'                # the second VALID
            '31/2/2026{RET}{SNAP} 1.12.2026{UP}'        # no such date; back to the number
            '{RET}{RET}{SNAP}'
            't{SNAP} '                                 # Total (a letter chooses)
            'fzeil{RET}{SNAP}{RET}Jan{RET}{RET}{CLR}Drachten{STOP}'      # Find by the first letters, change
            'fqqq{RET}{SNAP} ' 'b{SNAP}   {STOP}{SNAP} ', disk)
new = table(f['CUSTOMER.DBF'])
check('menu', '40 customers in the file' in s[0])
check('empty name', 'Please type a name' in s[1])
check('name known', 'in the file already' in s[2], s[2])
check('negative', '-5.00' in s[3] and 'Not a valid' not in s[3], s[3])
check('bad date', 'Not a valid value' in s[4] and '1234.57' in s[4], s[4])
check('41 now', '41 customers in the file' in s[5], s[5])
total = sum(round(float(r['BALANCE']) * 100) for r in old) + 123457
check('total', '%.2f' % (total / 100) in s[6], s[6])
check('found', 'Zeilstra' in s[7] and 'Sneek' in s[7], s[7])
check('not found', 'Not found.' in s[8], s[8])
names = [l.split()[1] for l in s[9].split('\n') if l.strip()[:1].isdigit()]
check('browse in order', len(names) > 15 and names == sorted(names, key=str.upper), s[9])
check('goodbye', 'Goodbye.' in s[10] and 'Press a key' in s[10], s[10])
check('old records', new[:40] == old)
check('new record', len(new) == 41 and new[40]['LASTNAME'].strip() == 'Zeilstra' and new[40]['BALANCE'] == '   1234.57' and new[40]['FIRSTNAME'].strip() == 'Jan'
      and new[40]['CITY'].strip() == 'Sneek' and new[40]['SINCE'] == '20261201' and new[40]['ACTIVE'] == 'T', new[40:])

# ---- tests/prg/tables.prg again, for what it leaves on the disk ----
source = open(os.path.join(ROOT, 'tests/prg/tables.prg')).read()
s, f = play('tables', source, ' ', disk)
new = table(f['CUSTOMER.DBF'])
check('100 records', len(new) == 100, len(new))
want = [dict(r) for r in old]
want[2].update(LASTNAME='Longer than sixt', BALANCE='%10.2f' % (float(old[2]['BALANCE']) + .05), SINCE='20240229', ACTIVE='F', PHONE='last change   ')
check('record 3', new[2] == want[2], new[2])
check('the others', new[:40] == want)
check('added', all(r['LASTNAME'].strip() == 'New %d' % (i + 1) and abs(float(r['BALANCE']) - (i + 1) / 4) < .006 for i, r in enumerate(new[40:])))

# ---- GETs on the fields themselves, RUN/STOP, an error with unsaved changes ----
s, f = play('direct', '''USE customer
GO 5
@ 3, 4 SAY "Name" GET lastname
@ 4, 4 SAY "Active" GET active
@ 5, 4 GET balance
READ
? LASTKEY()
@ 7, 4 GET city
READ
? LASTKEY(), city
SKIP
REPLACE city WITH "Napier"
? 1 / 0
''', '{CLR}Direct{RET}n{RET}7{SRET}{CLR}Nowhere{STOP}{SNAP} ', disk)
new = table(f['CUSTOMER.DBF'])
want = [dict(r) for r in old]
want[4].update(LASTNAME='Direct'.ljust(16), ACTIVE='F', BALANCE='      7.00')
want[5].update(CITY='Napier'.ljust(14))
check('GET on fields', new == want, [n for n, w in zip(new, want) if n != w])
check('RUN/STOP', '23' in s[0] and '27 ' + old[4]['CITY'].strip() in ' '.join(s[0].split()), s[0])
check('error on the screen', 'Error in line 13: division by zero' in s[0], s[0])

# ---- RUN a second time: nothing may be left from the first ----
source = '''? TYPED
'''.replace('TYPED', 'LASTKEY()') + '''PRIVATE a
a = "some " + "text"
USE customer
? TRIM(lastname), a
@ 5, 5 GET a
WAIT ""
IF RECNO() = 1
   city = 1
ENDIF
? nothing
'''
s, f = play('again', source, 'x{SNAP} y{SNAP} ', disk, more=('-again',))
check('twice the same', s[0] == s[1] and 'Smith some text' in s[0] and 'no such variable' in s[0], s[0] + s[1])

# ---- ? at the bottom scrolls; @ at the edges ----
s, f = play('scroll', '''FOR i = 1 TO 30
   ? "line", STR(i, 2)
NEXT
@ 0, 0 SAY "TL"
@ 24, 77 SAY "BR"
@ 2, 10 CLEAR TO 4, 20
@ 2, 10 TO 4, 20
WAIT ""
@ 25, 0 SAY "outside"
''', '{SNAP}  ', None)
l = s[0].split('\n')
check('scrolling', l[0].startswith('TLne') and l[0].endswith(' 6') and l[24].startswith('line 30') and l[24].endswith('BR'), s[0])
check('box', l[2][10] + l[2][20] + l[4][10] + l[4][20] == '\u250c\u2510\u2514\u2518', s[0])

print('%d checks, %s' % (checks, '%d FAILED' % bad if bad else 'all passed'))
sys.exit(bad != 0)

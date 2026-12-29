#!/usr/bin/env python3
"""session.py - whole programs with the 80 column screen, the keyboard and the disk, in the simulator.

    python3 tests/session.py [-v]       -v also shows the screens

The screens are read from the picture; the tables are read from the disk image afterwards."""
import datetime, os, re, struct, subprocess, sys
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
    if sys.stdout.isatty():                     # it takes some minutes: show that it is busy
        print('%d checks ...' % checks, end='\r', flush=True)


def play(name, source, keys, disk, end='back to BASIC', more=(), find=lambda name: None):
    """Returns the screens at every {SNAP}, and the files on the disk afterwards"""
    c = ketch.Compiler(source, find)
    p = c.compile()
    for i in range(1, 20):                      # (none left from an earlier run; empty: not made)
        path = os.path.join(run.OUT, '%s.%d' % (name, i))
        if os.path.exists(path):
            open(path, 'wb').close()
    text, how = run.run_pcode(name, p, keys=keys, disk=disk, more=more, parts=c.parts, game=c.game, extra=c.extra, text=c.textfile)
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
orders = open(os.path.join(ROOT, 'samples/orders.dbf'), 'rb').read()
rows = table(orders)
s, f = play('customer', source,
            '{SNAP}{RET}{SNAP}'                         # 0, 1: the day, the menu
            'n{RET}{SNAP}'                              # 2: New customer; no name: VALID says no
            'Smith{RET}{SNAP}'                          # 3: is there already
            '{CLR}Zeilstra{RET}{RET}{RET}Sneek{RET}{RET}{RET}'
            '-5{RET}{SNAP} 1234.567{RET}'               # 4: RANGE 0,
            '31/2/2026{RET}{SNAP} 1.12.2026{UP}'        # 5: no such date; back to the number
            '{RET}{RET}{SNAP}'                          # 6
            't{SNAP}{RET}'                              # 7: Totals (a letter chooses)
            'fzeil{RET}{SNAP}'                          # 8: Find by the first letters
            'c{RET}Jan{RET}{RET}{CLR}Drachten{STOP}{SNAP}l'     # 9: change
            'fsmi{RET}o{SNAP}{RET}'                     # 10: the orders of Smith
            'd{SNAP}{RET}l'                             # 11: can't be deleted
            'ftre{RET}n{SNAP}pc{CLR}Trembley{SRET}o{SNAP}{RET}l'  # 12, 13: the orders get the new name too
            'ftan{RET}d{SNAP}l'                         # 14: deleted
            'ezei{RET}{RET}100{RET}{RET}{SNAP}yyf'        # 15: an order
            'p2001{RET}{SNAP}y2002{RET}{SNAP}{RET}999{RET}{SNAP}{RET}{RET}'   # 16 - 18: payments
            'o{SNAP}pp'                                 # 19: overdue
            'm{SNAP}{RET}'                              # 20: months
            'bo{SNAP}{RET}{RET}{SNAP}{RET}'             # 21, 22: browse those that owe money
            'h{SNAP}yy{SNAP}{RET}'                      # 23, 24: housekeeping
            'fqqq{RET}{SNAP}{RET}'                      # 25
            'ba{SNAP}{STOP}l{SNAP} ',                   # 26, 27
            disk + [('orders.dbf', orders)], find=ketch.finder(os.path.join(ROOT, 'samples/customer.prg')))
new = table(f['CUSTOMER.DBF'])
TODAY = datetime.date(2026, 12, 25)
def day(r):
    return datetime.date(int(r['DAY'][:4]), int(r['DAY'][4:6]), int(r['DAY'][6:]))
def euro(cents):
    return '{:,.2f}'.format(cents / 100)
def cents(r, field='AMOUNT'):
    return round(float(r[field]) * 100)
check('today', 'date today? ' in s[0] and '25/12/2026' in s[0], s[0])
check('menu', '40 customers in the file' in s[1] and '24 orders' in s[1], s[1])
check('empty name', 'Please type a name' in s[2])
check('name known', 'in the file already' in s[3], s[3])
check('negative', '-5.00' in s[4] and 'Range: 0 to' in s[4], s[4])
check('bad date', 'Not a valid value' in s[5] and '1,234.57' in s[5], s[5])
check('41 now', '41 customers in the file' in s[6], s[6])
total = sum(cents(r, 'BALANCE') for r in old) + 123457
check('total', euro(total) in s[7] and euro(sum(map(cents, rows))) in s[7] and euro(sum(cents(r) for r in rows if r['PAID'] == 'F')) in s[7], s[7])
check('found', 'Zeilstra' in s[8] and 'Sneek' in s[8] and '0 years' in s[8], s[8])
check('changed', 'Jan' in s[9] and 'Sneek' in s[9] and 'Drachten' not in s[9], s[9])
smith = [r for r in rows if r['NAME'].strip() == 'Smith']
check('his orders', all(r['NUMBER'].strip() in s[10] and '%.2f' % float(r['AMOUNT']) in s[10] for r in smith) and s[10].count('open') == sum(r['PAID'] == 'F' for r in smith), s[10])
check('open orders', 'has open orders' in s[11], s[11])
check('next', 'Name     Tr' not in s[12] and 'Name     Um' in s[12] or 'Name     V' in s[12], s[12])
check('new name', 'Name     Trembley' in s[13] and '2008' in s[13] and '814.92' in s[13], s[13])
check('deleted', 'Tanaka' in s[14] and 'DELETED' in s[14], s[14])
check('order', '2025' in s[15] and '21.00' in s[15] and '121.00' in s[15] and '24/01/2027' in s[15], s[15])
check('payment', "O'Brien" in s[16] and '474.93' in s[16] and '%d days ago' % (TODAY - day(rows[0])).days in s[16], s[16])
check('paid already', 'paid already' in s[17], s[17])
check('no such order', 'no such order' in s[18], s[18])
late = [r for r in rows if r['PAID'] == 'F' and r is not rows[0] and (TODAY - day(r)).days > 30]
lines = [l for l in s[19].split('\n') if '/' in l and l.strip()[:2] == '20']
check('overdue', len(lines) == len(late) and all(int(l.split('  ')[-1].strip(' !')) == (TODAY - day(r)).days - 30 for l, r in zip(lines, late)), s[19])
check('overdue together', euro(sum(map(cents, late))) in s[19], s[19])
month = [sum(cents(r) for r in rows if day(r).month == m + 1) + (12100 if m == 11 else 0) for m in range(12)]
for x, l in zip(month, s[20].split('\n')[5:17]):
    check('months', euro(x) in l and abs(l.count('=') - x * 50 // max(month)) <= (x == max(month)), l)
names = [l.split()[1 - (l[0] != '*' and 1)] for l in (s[21] + s[22]).split('\n') if '/' in l and '.' in l]
owe = [r for r in new if float(r['BALANCE']) > 0]
check('browse those that owe', '%d customers' % (len(owe) + 1) in s[22] and names == sorted(names, key=str.upper), s[21] + s[22])
check('housekeeping', '2 deleted customers' in s[23] and 'Ready' in s[24], s[23] + s[24])
check('not found', 'Not found.' in s[25], s[25])
check('browse all', s[26].count('/') > 34, s[26])
check('goodbye', 'Goodbye.' in s[27] and 'Press a key' in s[27], s[27])
want = [dict(r) for r in old if r['LASTNAME'].strip() != 'Tanaka' and not r['deleted']]
want[1].update(LASTNAME='Trembley'.ljust(16))
want[3].update(BALANCE='%10.2f' % (float(want[3]['BALANCE']) - 474.93))      # (O'Brien)
check('old records', new[:38] == want, [(n, w) for n, w in zip(new, want) if n != w])
check('new record', len(new) == 39 and new[38]['LASTNAME'].strip() == 'Zeilstra' and new[38]['BALANCE'] == '   1355.57' and new[38]['FIRSTNAME'].strip() == 'Jan'
      and new[38]['CITY'].strip() == 'Sneek' and new[38]['SINCE'] == '20261201' and new[38]['ACTIVE'] == 'T', new[38:])
now = table(f['ORDERS.DBF'])
want = [dict(r, NAME=r['NAME'].replace('Tremblay', 'Trembley')) for r in rows]
want[0]['PAID'] = 'T'
want.append(dict(deleted=False, NUMBER='  2025', NAME='Zeilstra'.ljust(16), DAY='20261225', AMOUNT='   121.00', PAID='F'))
def paper(name):
    """What the printer got, as normal text; a character that a Commodore printer doesn't know is a mistake"""
    d = open(os.path.join(run.OUT, name + '.prn'), 'rb').read()
    return ''.join(chr(c + 32) if 65 <= c <= 90 else chr(c - 128) if 193 <= c <= 218 else '\n' if c == 13 else chr(c) if 32 <= c < 65 or c in (0xa4, 0xdd) else '<%d>' % c for c in d)
p = paper('customer')
check('overdue on paper', all('%6s  %s' % (r['NUMBER'].strip(), r['NAME'].replace('Tremblay', 'Trembley')) in p for r in late) and euro(sum(map(cents, late))) in p and p.count('\n') == 66 and '<' not in p, p)
p = f['INVOICE.PRN'].decode()
check('invoice in a file', 'INVOICE 2025' in p and 'Jan Zeilstra' in p and '121.00' in p and 'before 24/01/2027.' in p and p.endswith('\r\n\f') and p.count('\r\n') == p.count('\n') == 25, p)
check('orders', now == want, [(n, w) for n, w in zip(now, want) if n != w])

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

# ---- tests/prg/scopes.prg, for its numbers and what it leaves ----
source = open(os.path.join(ROOT, 'tests/prg/scopes.prg')).read()
for drive in ('1541', 'sd'):
    s, f = play('scopes', source, ' ', disk, more=('-sd',) if drive == 'sd' else ())
    want = [dict(r) for r in old if float(r['BALANCE'])]
    for i, r in enumerate(want):
        if r['COUNTRY'].strip() == 'Japan':
            r.update(BALANCE='%10.2f' % (float(r['BALANCE']) + 1), CITY=''.join(c.upper() if c.isascii() else c for c in r['CITY']))
    for r in want[:2]:
        r.update(PHONE='none'.ljust(14), FIRSTNAME='X'.ljust(12))
    want[5].update(PHONE='seven'.ljust(14))                 # (number 7, before PACK took out number 4)
    new = table(f['CUSTOMER.DBF'])
    check('scopes ' + drive, new == want, [(n, w) for n, w in zip(new, want) if n != w][:2])
v = [float(r['BALANCE']) for r in old]
out = open(os.path.join(ROOT, 'tests/prg/scopes.out')).read().split()
for x in (sum(b > 1000 for b in v), sum(r['COUNTRY'].strip() == 'New Zealand' and r['ACTIVE'] == 'T' for r in old), '%.2f' % sum(v),
          '%.2f' % sum(b for b, r in zip(v, old) if r['ACTIVE'] == 'T'), '%.2f' % (sum(v) / 40)):
    check('scopes.out has %s' % x, str(x) in out)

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

# ---- GET with PICTURE and RANGE ----
source = '''USE customer
code = "ab12"
tel = "0211234567"
price = 1234.50
age = 30
remark = SPACE(30)
name = "smith"
day = CTOD("24/12/2026")
@ 1, 2 SAY "Code" GET code PICTURE "!!-99"
@ 2, 2 SAY "Tel " GET tel PICTURE "@R (999) 999-9999"
@ 3, 2 SAY "Price" GET price PICTURE "99,999.99" RANGE 0, 5000
@ 4, 2 SAY "Age" GET age PICTURE "999" RANGE 18, VALID age <> 40
@ 5, 2 SAY "Note" GET remark PICTURE "@S10"
@ 6, 2 SAY "Name" GET name PICTURE "@!"
@ 7, 2 GET day RANGE CTOD("1/1/2026"), CTOD("31/12/2026")
@ 8, 2 SAY "Balance" GET balance PICTURE "@Z 9,999,999.99"
READ
@ 10, 2 SAY code + "|" + tel + "|" + STR(price, 8, 2) + "|" + STR(age, 3) + "|" + TRIM(remark) + "|" + name + "|" + DTOC(day)
@ 11, 2 SAY price PICTURE "$$,$$9.99"
WAIT ""
'''
s, f = play('pictures', source,
            '{SNAP}'
            'xyz{RIGHT}{DEL}3{RET}'                     # over the -; no letter there
            '03a4{LEFT}9{RET}'
            '6000{RET}{SNAP} 99.5{RET}'                 # out of range
            '17{RET}{SNAP} 40{RET}{HOME}4x1{RET}'       # RANGE, VALID, no letters in a number
            'This is longer than ten{SNAP}{RET}'
            'jo{RET}'
            '1/1/2027{RET}{SNAP} 24/12/2026{RET}'
            '{RET}{SNAP}  ', disk)
new = table(f['CUSTOMER.DBF'])
def line(n, y):
    return ' '.join(s[n].split('\n')[y].replace('\u2588', ' ').split())
check('shown', line(0, 2) == 'Tel (021) 123-4567' and line(0, 3) == 'Price 1,234.50' and line(0, 6) == 'Name SMITH' and line(0, 8) == 'Balance 1,250.50', s[0])
check('range', line(1, 0) == 'Range: 0 to 5000' and line(2, 0) == 'Range: 18 to' and '01/01/2026 to 31/12/2026' in line(4, 0), s[1] + s[2] + s[4])
check('@S10', 'than ten' in line(3, 5) and 'longer' not in line(3, 5), s[3])
check('typed', line(5, 10) == 'XY-3|0391234567| 99.50| 41|This is longer than ten|JOITH|24/12/2026', s[5])
check('SAY PICTURE', line(5, 11) == '$$$$99.50', s[5])
check('balance as it was', new == old)

# ---- The sample that works with any table: macros ----
for drive in (), ('-sd',):
    s, f = play('look', open(os.path.join(ROOT, 'samples/look.prg')).read(), '{SNAP}{RET}{SNAP}' 'nn{SNAP}' 'cNew{SRET}{SNAP}' 'g40{RET}'
                'c{DOWN}{DOWN}{DOWN}{CLR}Somewhere{RET}{RET}{RET}12.5{RET}{RET}n{SRET}d{SNAP}l' '{DOWN}{RET}{SNAP}l' '{STOP} ', disk + [('orders.dbf', orders)], more=drive)
    check('a menu of tables', 'CUSTOMER.DBF' in s[0] and 'ORDERS.DBF' in s[0], s[0])
    check('the box is whole', all(t.split('\n')[2].startswith('\u2514') and t.split('\n')[2].endswith('\u2518') for t in s))
    check('all fields', all(n in s[1] for n in old[0] if n != 'deleted') and 'Smith & Sons' in s[1] and '1250.50' in s[1] and 'record 1 of 40' in s[1], s[1])
    check('record 3', 'record 3 of 40' in s[2] and old[2]['PHONE'].strip() in s[2], s[2])
    check('deleted', 'DELETED' in s[4] and 'Somewhere' in s[4], s[4])
    check('another table', 'NUMBER' in s[5] and 'AMOUNT' in s[5] and '474.93' in s[5], s[5])
    new = table(f['CUSTOMER.DBF'])
    want = [dict(r) for r in old]
    want[2]['LASTNAME'] = 'New' + want[2]['LASTNAME'][3:]
    want[39].update(CITY='Somewhere'.ljust(14), BALANCE='     12.50', ACTIVE='F', deleted=True)
    check('changed with macros', new == want, [(n, w) for n, w in zip(new, want) if n != w])

s, f = play('lookmany', open(os.path.join(ROOT, 'samples/look.prg')).read(), '{SNAP}' '+{SNAP}{HOME}o{SNAP}{RET}b{DOWN}{DOWN}{SNAP}{RET}{SNAP}l{STOP} ',
            disk + [('orders.dbf', orders)] + [('t%02d.dbf' % i, orders) for i in range(16)])
line = lambda s, n: s.split('\n')[n]
check('16 of the 18 tables', 'CUSTOMER.DBF' in s[0] and 'T13.DBF' in s[0] and 'T14.DBF' not in s[0], s[0])
check('the second page', 'T15.DBF' in s[1] and 'CUSTOMER.DBF' not in s[1], s[1])
check('a letter goes there', '\u2588' in [l for l in s[2].split('\n') if 'ORDERS.DBF' in l][0], s[2])
check('browse', 'NUMBER' in line(s[3], 3) and '2003' in line(s[3], 7) and '\u2588' in line(s[3], 7) and '474.93' in line(s[3], 5), s[3])
check('at the record of the list', 'record 3 of' in s[4], s[4])

# ---- ACHOICE() ----
s, f = play('achoice', '''DECLARE m[12], can[8]
FOR i = 1 TO 8
   m[i] = SUBSTR("AppleBreadCreamDatesEggs Fish GrapeHoney", i * 5 - 4, 5)
   can[i] = i <> 1 .AND. i <> 4
NEXT
@ 4, 9 TO 10, 21
n = ACHOICE(5, 10, 9, 20, m)
? n, LASTKEY()
n = ACHOICE(5, 30, 9, 40, m, .T., "Func", 4, 2)
? n
n = ACHOICE(5, 50, 9, 60, m, can)
? n
i = ACHOICE(5, 50, 9, 60, m, .F.)
j = ACHOICE(5, 50, 9, 60, m)
CLEAR
? n, i, j, LASTKEY()
WAIT ""

FUNCTION Func(mode, item, line)
@ 22, 0 SAY STR(mode, 3) + STR(item, 3) + STR(line, 3) + STR(LASTKEY(), 4)
IF mode = 3 .AND. LASTKEY() = 13
   RETURN 1
ENDIF
RETURN IIF(mode = 3, 3, 2)
''', '{SNAP}{DOWN}{DOWN}{UP}{SNAP}h{SNAP}{RET}{SNAP}c{SNAP}{RET}{DOWN}{UP}{UP}{DOWN}{SNAP}{RET}{CLR}{STOP}{SNAP}  ', [])
bar = lambda s: [l.strip(' |\u2588')[-5:] for l in s.split('\n') if '\u2588\u2588' in l]
check('the bar', [bar(x) for x in s[:3]] == [['Apple'], ['Bread'], ['Honey']], s[:3])
check('it moves the list', 'Dates' in line(s[2], 5) and 'Cream' not in s[2], s[2])
check('first item and line', 'Dates\u2588' in line(s[3], 7) and 'Bread' in line(s[3], 5) and '8         13' in s[3], s[3])
check('the function', ' 3  4  2  99' in s[4] and 'Cream\u2588' in s[4], s[4])
check('not all can be chosen', 'Cream\u2588' in s[5], s[5])
check('what it gives', [l.split() for l in s[6].split('\n') if l.strip()][0][:4] == ['3', '0', '0', '27'], s[6])

# ---- DBEDIT() ----
s, f = play('dbedit', '''SELECT 1
USE customer
INDEX ON UPPER(lastname) TO cust
SELECT 2
USE orders
SET RELATION TO UPPER(name) INTO customer
DECLARE c[6], h[2], p[2]
c[1] = "number"
c[2] = "customer->lastname"
c[3] = "day"
c[4] = "amount"
c[5] = "customer->active"
c[6] = "customer->balance"
DBEDIT(3, 1, 22, 78, c)
CLEAR
SELECT customer
GO TOP
c[1] = "lastname"
c[2] = "balance"
c[3] = ""
h[1] = "Name"
h[2] = "Owes"
p[1] = "@!"
p[2] = "99,999.99"
DBEDIT(3, 1, 10, 50, c, "Edit()", p, h)
SET FILTER TO balance > 99999
GO TOP
DBEDIT(12, 0, 20, 79, c, "Edit")
CLEAR
? EOF()
WAIT ""

FUNCTION Edit(mode, col)
LOCAL f := IIF(col = 1, "lastname", "balance"), r := ROW(), k := COL()
@ 22, 0 SAY STR(mode, 3) + STR(col, 3) + STR(LASTKEY(), 4) + STR(r, 3) + STR(k, 4)
IF mode = 4
   DO CASE
   CASE LASTKEY() = 27
      RETURN 0
   CASE LASTKEY() = 13
      @ r, k GET &f
      READ
   CASE CHR(LASTKEY()) = "g"
      GO 12
      RETURN 2
   ENDCASE
ENDIF
RETURN 1
''', '{SNAP}+{UP}{UP}{DOWN}{DOWN}{SNAP}{CLR}{HOME}{DOWN}{RIGHT}{RIGHT}{SNAP}{STOP}'
            '{SNAP}{UP}{SNAP}{RIGHT}{RET}5{RET}{SNAP}g{SNAP}{STOP}{SNAP}{DOWN}{STOP}{SNAP}  ', disk + [('orders.dbf', orders)])
of = {r['LASTNAME'].strip().upper(): r for r in old}
for n, l in enumerate(s[0].split('\n')[5:23]):
    cells = [x.strip(' \u2588') for x in l.split('|')]
    o, who = rows[n], of[rows[n]['NAME'].strip().upper()]
    d = o['DAY']
    check('orders with their customers', cells == [o['NUMBER'].strip(), who['LASTNAME'].strip(), '%s/%s/%s' % (d[6:], d[4:6], d[:4]), o['AMOUNT'].strip(), who['ACTIVE'], who['BALANCE'].strip()], l)
check('the second page', '2020' in line(s[1], 6) and '\u2588' in line(s[1], 5) and '2019' in line(s[1], 5), s[1])
check('the third column', '\u2588' not in line(s[2], 6)[:29] and '2002' in line(s[2], 6), s[2])
byname = sorted(old, key=lambda r: r['LASTNAME'].upper())
check('heading and picture', 'Name' in line(s[3], 3) and '     Owes' in line(s[3], 3) and 'ANDERSSON' in line(s[3], 7) and ' 6,600.00' in line(s[3], 7), s[3])
check('edited in the list', '\u25885.00' in line(s[5], 5) and ' 4  2  13  5' in s[5], s[5])
check('the function goes elsewhere', 'BROWN' in s[6] and '\u2588' in [l for l in s[6].split('\n') if 'BROWN' in l][0], s[6])
check('no records', line(s[7], 14).count('\u2588') > 9 and not line(s[7], 14).strip(' \u2588|'), s[7])
check('saved', [r['BALANCE'].strip() for r in table(f['CUSTOMER.DBF']) if r['LASTNAME'] == byname[0]['LASTNAME']] == ['5.00'])

# ---- One program starts another: RUN ----
def chain(name, programs, keys, disk, more=(), find=lambda name: None, spoil=lambda n, d: d, end='back to BASIC'):
    """The first one starts; the others are .KR files. Returns as play()"""
    taken, parts, first = set(), [], None
    for n, source in programs:
        c = ketch.Compiler(source, find, n, taken)
        p = c.compile()
        first = first or p
        parts += c.parts + [(n.upper() + '.KR', spoil(n, b'KR' + p))]
        taken |= {x for x, _ in c.parts}
    text, how = run.run_pcode(name, first, keys=keys, disk=disk, more=more, parts=parts)
    check(name + ' ends', how.startswith(end), how)
    return [screen.text(open(os.path.join(run.OUT, '%s.%d' % (name, i)), 'rb').read()) for i in range(1, keys.count('{SNAP}') + 1)], files(os.path.join(run.OUT, name + '.d64')), taken


samples = [(n, open(os.path.join(ROOT, 'samples', n + '.prg')).read()) for n in ('menu', 'guess', 'look')]
dbu_path = os.path.join(ROOT, 'samples/dbu/dbu.prg')
samples.append(('dbu', open(dbu_path).read()))
for drive in (), ('-1541',), ('-sd',):
    s, f, _ = chain('menu', samples, '{RET}50{RET}{STOP}n{SNAP}{DOWN}{RET}{SNAP}{RET}b{SNAP}{RET}l{STOP}{SNAP}c{SNAP}{STOP}l{UP}{RET}{SNAP}  ', disk + [('orders.dbf', orders)], more=drive,
                    find=ketch.finder(dbu_path))
    check('to a table in DBU', 'CUSTOMER' in s[4] and 'Smith\u2588' in s[4], s[4])
    check('from the menu to a game and back', all('WHAT SHALL' in s[i] and '(G)uess\u2588the' in s[i] for i in (0, 3)), s[0] + s[3])
    check('to a program with files', 'CUSTOMER.DBF\u2588' in s[1] and 'Smith & Sons' in s[2], s[1] + s[2])
    check('the end', 'Goodbye!' in s[5], s[5])

first = '''PRIVATE x
x = "abc"
USE customer
REPLACE city WITH "Rotterdam"
? Twice("one"), PCOUNT()
SET PRINTER TO page
SET PRINT ON
? "on paper"
SET PRINT OFF
@ 10, 0 GET x VALID Leave()
READ

FUNCTION Leave
   GO 2
   REPLACE city WITH "Zwolle"
   DECLARE names[9]
   n = ADIR("*.KR", names)
   RUN (names[ASCAN(names, "SECOND")]) WITH "Hello " + REPLICATE("x", 249)
RETURN .T.
'''
second = '''PARAMETERS a, b
? PCOUNT(), LEN(a), LEFT(a, 8), TYPE("b"), TYPE("x"), SELECT(), FCOUNT(), LASTKEY(), Twice("two"), COL()
USE customer
? city
SKIP
? city
WAIT ""
RUN third
'''
third = '''? "third", PCOUNT()
WAIT ""
third = "nowhere  "
%s
? "not here"
'''
twice = lambda n: 'FUNCTION Twice(s)\nRETURN s + s\n' if n == 'TWICE' else None
for what, line, message in ('missing', 'RUN &third', 'line 4: A file of the program'), ('a number', 'RUN second WITH 5', 'line 4: wrong type'):
    s, f, taken = chain('run', [('first', first), ('second', second), ('third', third % line)], '{RET}{SNAP} {SNAP} {SNAP} ', disk, find=twice)
    check('each has its own files', {'TWICE.KP', 'TWICE-2.KP'} <= taken, taken)
    words = s[0].split()
    check('what the second one gets', words[:9] == ['1', '255', 'Hello', 'xx', 'U', 'U', '1', '0', '0'] and 'twotwo' in words, s[0])
    check('saved before it starts', 'Rotterdam' in words and 'Zwolle' in words, s[0])
    check('the printer file is closed', b'on paper' in f['PAGE.PRN'], f.keys())
    check('nothing for the third', s[1].split()[:2] == ['third', '0'], s[1])
    check('RUN: ' + what, message in s[2] and 'not here' not in s[2], s[2])
s, f, _ = chain('damaged', [('first', 'RUN second\n'), ('second', second)], '{SNAP} ', disk, find=twice, spoil=lambda n, d: d[:150] if n == 'second' else d)
check('a damaged program', 'Wrong p-code' in s[0], s[0])

# ---- DBU ----
def dbu(keys, disk, more=()):
    return play('dbu', open(dbu_path).read(), keys, disk, 'waits for a key', more, ketch.finder(dbu_path))


for drive in (), ('-sd',):
    # change, delete, find, next, index, SEEK, only some, a total, print
    s, f = dbu('{SNAP}oc{RET}{RIGHT}{RET}Joe{SRET}{LEFT}df{SNAP}anak{RET}{SNAP}n{SNAP}{RET}im{RET}fdub{RET}{SNAP}{RIGHT}{RIGHT}{RIGHT}o{SNAP}cland{RET}'
               '{RIGHT}{RIGHT}{RIGHT}t{SNAP} mp{RET}fout{RET}{SNAP}{STOP}{SNAP}', disk + [('orders.dbf', orders)], drive)
    bar = lambda s: [l for l in s.split('\n')[3:22] if '\u2588' in l][0]
    check('the menu of DBU', '(O)pen\u2588a' in s[0] and '(O)pen\u2588a' in s[8], s[0])
    check('find and next', 'Find in LASTNAME' in s[1] and 'Tanaka' in bar(s[2]) and 'No more' in s[3], s[2] + s[3])
    check('an index and SEEK', 'index LASTNAME' in s[4] and 'Dubois\u2588' in bar(s[4]), s[4])
    check('only where', '(C)ontains' in s[5] and 'only CITY contains LAND' in s[6], s[6])
    want = [float(r['BALANCE']) for r in old if 'LAND' in r['CITY'].upper()]
    check('total', 'BALANCE: %d records, total %.2f' % (len(want), sum(want)) in s[6], s[6])
    check('on paper', sum('land' in l for l in f['OUT.TXT'].decode('latin1').split('\r')) == len(want) and b'page 1' in f['OUT.TXT'], f['OUT.TXT'])
    check('an index with the right name', 'LASTNAME.64X' in f, f.keys())
    check('changed and deleted', table(f['CUSTOMER.DBF'])[0]['FIRSTNAME'].startswith('Joe') and table(f['CUSTOMER.DBF'])[0]['deleted'])
    # other fields: LASTNAME gets another name and is longer, FIRSTNAME goes, ZIP comes
    s, f = dbu('fc{RET}{RET}{CLR}NAME{RET}c20{RET}{DOWN}d{SNAP}i{SNAP}zip{RET}n5{RET}0{RET}s{SNAP}', disk, drive)
    new = table(f['CUSTOMER.DBF'])
    check('other fields', list(new[0]) == ['deleted', 'NAME', 'ZIP'] + list(old[0])[3:], (list(new[0]), s))
    check('the records are still there', [(r['NAME'].strip(), r['CITY'], r['BALANCE'], r['ACTIVE']) for r in new] ==
          [(r['LASTNAME'].strip(), r['CITY'], r['BALANCE'], r['ACTIVE']) for r in old], new[:2])
    check('nothing left behind', not {'DBUTEMP.DBF', 'DBUNEW.DBF', 'DBUOLD.DBF'} & set(f), f.keys())
    # a new table: mistakes first
    s, f = dbu('n{RET}1CODE{RET}c6{RET}s{SNAP}{RET}{RET}CODE {RET}{STOP}aprice{RET}n8{RET}2{RET}aday{RET}ds{SNAP}tools{RET}'
               'aAB1{RET}12.5{RET}1/2/2026{RET}aXX{SRET}{SNAP}{STOP}', disk, drive)
    check('a name begins with a letter', 'begins with a letter' in s[0], s[0])
    check('a new table', 'TOOLS.DBF' in f and table(f['TOOLS.DBF']) == [
        {'deleted': False, 'CODE': 'AB1   ', 'PRICE': '   12.50', 'DAY': '20260201'}, {'deleted': False, 'CODE': 'XX    ', 'PRICE': '        ', 'DAY': '        '}], s)
# Many fields: little memory is left, and the code that runs must go away for a moment (that crashed)
for n, keys in (20, 'f{RET}{RET}{CLR}G01{RET}c12{RET}'), (32, 'f{RET}{DOWN}{DOWN}d'):
    head = struct.pack('<BBBBIHH20x', 3, 126, 1, 1, 60, 33 + 32 * n, 1 + n * 10) + b''.join(struct.pack('<11sc4xBB14x', b'F%02d' % (i + 1), b'C', 10, 0) for i in range(n)) + b'\r'
    wide = head + b''.join(b' ' + b''.join((b'r%d-%d' % (r, i)).ljust(10) for i in range(n)) for r in range(60)) + b'\x1a'
    s, f = dbu('o{RET}{RIGHT}im{RET}e{SRET}t mp{RET}f{RET}m' + keys + 's{SNAP}', [('wide.dbf', wide)])
    new = table(f['WIDE.DBF'])
    want = [('G01' if n == 20 else 'F01'), 'F02'] + ['F%02d' % i for i in range(3 + (n == 32), n + 1)]
    check('%d fields' % n, list(new[0])[1:] == want and [r[want[0]].strip() + r['F%02d' % n].strip() for r in new] == ['r%d-0r%d-%d' % (r, r, n - 1) for r in range(60)], (list(new[0]), s))
# ---- Text files: what is on the disk, on every kind of drive ----
for drive in (), ('-1541',), ('-sd',):
    s, f = play('text', '''USE customer
COPY TO a SDF
COPY TO b.csv FIELDS lastname, balance, since, active DELIMITED
CREATE TABLE names (lastname C(16), balance N(9,2), since D)
APPEND FROM b.csv DELIMITED FOR balance > 5000
? RECCOUNT(), lastname
WAIT ""
''', '{SNAP}  ', disk, more=drive)
    lines = ['%s%s' % (''.join(r[k] for k in list(r)[1:]), '') for r in old]
    check('SDF', f['A.TXT'].decode('cp437').split('\r\n') == lines + ['\x1a'], f['A.TXT'][:300])
    lines = ['"%s",%s,%s,%s' % (r['LASTNAME'].strip(), r['BALANCE'].strip(), r['SINCE'], r['ACTIVE']) for r in old]
    check('DELIMITED', f['B.CSV'].decode('cp437').split('\r\n') == lines + ['\x1a'], f['B.CSV'][:300])
    want = [(r['LASTNAME'], r['BALANCE'].strip(), r['SINCE']) for r in old if float(r['BALANCE']) > 5000]
    check('and back', [(r['LASTNAME'], r['BALANCE'].strip(), r['SINCE']) for r in table(f['NAMES.DBF'])] == want and s[0].split()[0] == str(len(want)), s[0])
    # the disk is full
    s, f = play('textfull', '''USE customer
BEGIN SEQUENCE
   COPY TO a SDF
RECOVER
   ? MESSAGE()
END
? FILE("A.TXT")
WAIT ""
''', '{SNAP}  ', disk + [('rest', bytes(254 * 535))], more=drive) if drive != ('-sd',) else (['72 .F.'], 0)
    check('no room for the text file', '72' in s[0] and '.F.' in s[0], s[0])

# (O)nly, (W)rite it yourself: a condition in a macro. First a wrong one
for drive in (), ('-sd',), ('-1541',):
    s, f = dbu('oc{RET}owcity + 1{RET}{SNAP}{RET}owcountry = "Canada" .or. balance > 1000 .and. active{RET}{SNAP}', disk, drive)
    want = [r for r in old if r['COUNTRY'].startswith('Canada') or float(r['BALANCE']) > 1000 and r['ACTIVE'] in 'TY']
    check('a wrong condition', 'That is no condition' in s[0], s[0])
    lines = [l for l in s[1].split('\n')[4:22] if l.strip()]
    check('a condition that the user writes', len(lines) == min(len(want), 18) and all(r['LASTNAME'].strip() in l for r, l in zip(want, lines)) and 'only country = ' in s[1], (len(want), s[1]))
# A bit less memory each time: code must be able to go away also when there is hardly any room for the texts of its variables
for size in range(160, 460, 23):
    ketch.POOL, normal = size, ketch.POOL
    s, f = dbu('fc{RET}{RET}{CLR}NAME{RET}{DOWN}ds{SNAP}', disk)
    ketch.POOL = normal
    check('%d bytes less' % size, list(table(f['CUSTOMER.DBF'])[0])[1] == 'NAME', s[0])
s, f = dbu('ct{RET}bak{RET}rt{RET}neu{RET}eto{RET}y{SNAP}', disk + [('orders.dbf', orders)])
check('copy, rename, erase', f.get('NEU.DBF') == sample and 'BAK.DBF' not in f and 'ORDERS.DBF' not in f, f.keys())

# ---- BEGIN SEQUENCE, with a form and with a full disk; SET COLOR ----
s, f = play('sequence', '''x = 5
BEGIN SEQUENCE
   @ 1, 1 GET x VALID Check(x)
   READ
   ? "not here"
RECOVER
   @ 5, 1 SAY "caught: " + MESSAGE()
END
BEGIN SEQUENCE
   @ 1, 1 GET x VALID Check(x)
   READ
RECOVER
   @ 7, 1 SAY "never"
END
@ 8, 1 SAY x
SET COLOR TO R+/G, N/W, G
@ 10, 10 SAY "red"
@ 12, 10 TO 14, 21
SET COLOR TO
@ 16, 10 SAY "white"
WAIT ""

FUNCTION Check(v)
IF v = 9
   BEGIN SEQUENCE
      ? 1 / 0
   END
ENDIF
IF v = 7
   ? 1 / 0
ENDIF
RETURN .T.
''', '7{RET}9{RET}{SNAP}  ', None)
check('an error in a VALID', 'caught: division by zero' in s[0] and 'never' not in s[0] and s[0].split('\n')[8].strip() == '9', s[0])
mem = open(os.path.join(run.OUT, 'sequence.1'), 'rb').read()
places = (10, 5), (10, 6), (10, 7), (12, 5), (14, 10), (16, 5), (20, 5)
check('colours', [mem[0xcc00 + y * 40 + x] for y, x in places] == [0xa5, 0xa5, 0x16, 0xa5, 0xa5, 0x16, 0x16], [hex(mem[0xcc00 + y * 40 + x]) for y, x in places])
for drive in (), ('-sd',):
    s, f = play('full', '''USE customer
FOR i = 1 TO 400
   BEGIN SEQUENCE
      APPEND BLANK
      REPLACE lastname WITH "N" + LTRIM(STR(i))
   RECOVER
      ? "full", MESSAGE()
      EXIT
   END
NEXT
ERASE fill0
ERASE fill1
BEGIN SEQUENCE
   COMMIT
   ? "saved", LASTREC()
RECOVER
   ? "no", MESSAGE()
END
USE
WAIT ""
''', '{SNAP}  ', disk + [('fill%d' % i, b'x' * 30000) for i in range(4)], more=drive)
    new = table(f['CUSTOMER.DBF'])
    check('a full disk', 'full 72,DISK FULL' in s[0] and 'saved' in s[0] and [r['LASTNAME'].strip() for r in new[40:-1]] == ['N%d' % i for i in range(1, len(new) - 40)] and len(new) > 80, s[0])

# ---- SHOP: the first start, customers, articles ----
SHOP = os.path.join(ROOT, 'samples/shop')


def shop(name, keys, disk, more=()):
    return chain(name, [(n, open(os.path.join(SHOP, n + '.prg')).read()) for n in ('shop', 'people', 'goods', 'invoice', 'money', 'pcfiles')], keys, disk, more,
                 ketch.finder(os.path.join(SHOP, 'none.prg')), end='waits for a key')[:2]


for drive in (), ('-sd',):
    s, f = shop('shop', 'n26/12/2026{RET}{CLR}Kiwi Boats{RET}1 Quay St{RET}Auckland{SRET}{SNAP}c Smith{SRET}'.replace('c Smith', 'cSmith') +
                'nAdams{RET}{RET}{RET}Napier{SRET}nNobody{RET}{STOP}nfsm{RET}{SNAP}{RET}{RET}{RET}{RET}Zwolle{SRET}{HOME}dy{STOP}'
                'aROPE12{RET}Rope 12 mm{RET}m{RET}2.5{RET}1.2{RET}{RET}100{RET}20{RET}Lines{RET}'
                'nANC1{RET}Anchor{RET}{RET}189{RET}{RET}{RET}3{RET}5{SRET}wy{SNAP}wnii4{RET}{SNAP}nROPE12{RET}{SNAP}{RET}{STOP}'
                'th{RET}{SNAP}{STOP}l'.replace('th{RET}', 'tanch{RET}'), [('none', b'x')], drive)
    check('the menu of the shop', 'Kiwi Boats' in s[0] and '26/12/2026' in s[0], s[0])
    check('find a customer', 'Smith' in bar(s[1]) or '1 | Smith' in bar(s[1]).replace('\u2588', ' '), s[1])
    new = table(f['CUSTOMER.DBF'])
    check('customers', [(r['NUMBER'].strip(), r['NAME'].strip(), r['TOWN'].strip()) for r in new] == [('1', 'Smith', 'Zwolle')], new)
    check('what to order', 'ANC1' in s[2] and 'ROPE12' not in s[2], s[2])
    check('goods come in', '7.00' in bar(s[3]), s[3])
    check('a code only once', 'already' in s[4], s[4])
    check('find a word', 'ANC1' in bar(s[5]), s[5])
    new = table(f['ARTICLE.DBF'])
    check('articles', [(r['CODE'].strip(), r['UNIT'].strip(), r['PRICE'].strip(), r['STOCK'].strip()) for r in new] == [('ROPE12', 'm', '2.50', '100.00'), ('ANC1', 'each', '189.00', '7.00')], new)

examples = [(n, open(os.path.join(SHOP, n), 'rb').read()) for n in ('excust.dbf', 'exart.dbf', 'exinv.dbf', 'exline.dbf', 'expay.dbf')]
s, f = shop('example', 'y26/12/2026{RET}{SRET}c{SNAP}{STOP}aw{SNAP}y{SNAP}{STOP}ee{SNAP}no{RET}ee{SNAP}yes{RET}{RET}ycOwn{SRET}{SNAP}{STOP}ex{SNAP}yes{RET}{RET}c{SNAP}{STOP}', examples)
check('the example', 'A. Schmidt' in s[0] and 'Dolphin Watch' in s[0], s[0])
check('what to order in the example', all(c in s[2] for c in ('AID1', 'ANC10', 'PAINTB', 'ROPE16', 'SHACK10', 'VESTC')) and 'WORK' not in s[2], s[2])
check('empty', '1 | Own' in s[5].replace('\u2588', ' ') and 'Schmidt' not in s[5], s[5])
check('the example again', 'A. Schmidt' in s[7] and 'Own' not in s[7] and f['CUSTOMER.DBF'] == examples[0][1] and f['ARTICLE.DBF'] == examples[1][1], s[7])
s, f = shop('empty', 'n26/12/2026{RET}{SRET}', examples)
fields_of = lambda d: [(d[i:i + 11].split(b'\0')[0], d[i + 11], d[i + 16], d[i + 17]) for i in range(32, struct.unpack('<H', d[8:10])[0] - 1, 32)]
check('the example has the same fields', all(fields_of(f[a]) == fields_of(b[1]) for a, b in zip(('CUSTOMER.DBF', 'ARTICLE.DBF', 'INVOICE.DBF', 'LINE.DBF', 'PAYMENT.DBF'), examples)))

# quotes and invoices
now = [(n.replace('ex', '').replace('cust', 'customer').replace('art', 'article').replace('inv', 'invoice').replace('pay', 'payment'), d) for n, d in examples]
begin = '26/12/2026{RET}'
kept = [('settings.dbf', f['SETTINGS.DBF'])] + now
num = lambda r, *names: [r[n].strip() for n in names]
s, f = shop('invoice', begin + 'q{RET}ed{RET}{RET}100{RET}{RET}tnAs agreed by phone{RET}1{RET}-10{RET}{SNAP}sn' +
            '{RET}isn{SNAP}sq{SNAP}{RET}in{SNAP}dy{SNAP}saf1009{RET}{RET}{SNAP}{STOP}sl{SNAP}sp{SNAP}{STOP}', kept)
check('change a quote', all(c in s[0].replace('\u2588', ' ') for c in ('100.00', 'As agreed', '404.00')) and 'VESTA' not in s[0], s[0])
rows, lines = table(f['INVOICE.DBF']), table(f['LINE.DBF'])
check('an invoice of a quote', num(rows[-1], 'KIND', 'NUMBER', 'TOTAL', 'TAX', 'REF', 'LINES', 'FIRST') == ['I', '1016', '404.00', '54.00', 'Quote 104', '3', '62'] and rows[18]['STATE'] == 'D', rows[-2:])
check('the lines', [l['deleted'] for l in lines[55:]] == [True] * 3 + [False] * 6 and [num(l, 'KIND', 'QTY') for l in lines[61:]] == [['I', '100.00'], ['I', '6.00'], ['I', '1.00']], lines[55:])
check('only quotes', '| 1015' not in s[2].replace('  ', ' ') and '104' in s[2], s[2])
check('a quote deleted', rows[18]['deleted'] and '| 104' not in s[4].replace('    ', ' '), s[4])
check('look at one', 'Invoice 1009 for Sea Scouts' in s[5] and '357.65' in s[5], s[5])
check('too late', '1006' in s[6] and '1007' in s[6] and '1003' not in s[6] and '1015' not in s[6], s[6])
check('not paid', '1015' in s[7] and '1014' not in s[7], s[7])
stock = {r['CODE'].strip(): r['STOCK'].strip() for r in table(f['ARTICLE.DBF'])}
check('the stock', (stock['ROPE08'], stock['CLEAT15'], stock['VESTA']) == ('320.00', '3.00', '12.00'), stock)
check('owes', num(table(f['CUSTOMER.DBF'])[12], 'OWES', 'LAST') == ['404.00', '20261226'])

# an article was deleted since the quote, so the others moved; the prices are without the tax; a printer
raw = dict(now)['article.dbf']
hd, sz = struct.unpack('<HH', raw[8:12])
raw = raw[:4] + struct.pack('<I', 35) + raw[8:hd] + raw[hd + sz:]
own = bytearray(kept[0][1])
hd = struct.unpack('<H', own[8:10])[0]
at = hd + 1 + sum(own[i + 16] for i in range(32, hd - 1, 32) if own[i:i + 9] and own[i:i + 11].split(b'\0')[0] in (b'NAME', b'LINE1', b'LINE2', b'PHONE', b'TAXNO', b'BANK', b'TAXNAME', b'TAXRATE'))
own[at:at + 1] = b'F'
s, f = shop('invoice2', begin + 'q{RET}i{SNAP}syp{SNAP}{STOP}', [('settings.dbf', bytes(own))] + [(n, raw if n == 'article.dbf' else d) for n, d in now])
stock = {r['CODE'].strip(): r['STOCK'].strip() for r in table(f['ARTICLE.DBF'])}
check('the articles moved', (stock['ROPE12'], stock['CLEAT15'], stock['VESTA']) == ('260.00', '3.00', '4.00'), stock)
check('tax on top', '1707.75' in s[0] and '222.75' in s[0], s[0])

# an empty shop
s, f = shop('noinvoice', 'n26/12/2026{RET}{SRET}qi{RET}{SNAP}{RET}{STOP}cOwn{SRET}{STOP}qi1{RET}{RET}{RET}tyWork{RET}{RET}5{RET}s{SNAP}n{STOP}', examples)
check('no customers', 'no customers yet' in s[0], s[0])
rows = table(f['INVOICE.DBF'])
check('the first invoice', [num(r, 'KIND', 'NUMBER', 'NAME', 'TOTAL') for r in rows] == [['I', '1001', 'Own', '5.00']], rows)

# payments and totals
rows = [r for r in table(dict(now)['invoice.dbf']) if r['KIND'] == 'I']
cents = lambda r, n: int(r[n].replace('.', ''))
money = lambda c: '{:,.2f}'.format(c / 100)
paid = table(dict(now)['payment.dbf'])
owed = lambda r: cents(r, 'TOTAL') - cents(r, 'PAID')
check('the example: what is paid', all(sum(cents(p, 'AMOUNT') for p in paid if p['INVOICE'] == r['NUMBER']) == cents(r, 'PAID') for r in rows))
check('the example: who owes', all(cents(c, 'OWES') == sum(owed(r) for r in rows if r['CUSTNO'] == c['NUMBER']) for c in table(dict(now)['customer.dbf'])))
s, f = shop('money', begin + 'pws{SNAP}{RET}os{SNAP}{STOP}t{RET}{RET}s{SNAP}{RET}' +
            'p{RET}{RET}{RET}b{RET}{RET}700{RET}n{RET}{RET}100{RET}c{RET}{RET}-50{RET}o{STOP}l{STOP}t{RET}{RET}fof{SNAP}', kept)
late = [r for r in rows if r['DUE'] < '20261226' and owed(r)]
check('who owes money', money(sum(map(owed, rows))) in s[0] and money(sum(map(owed, late))) in s[0] and '1003' not in s[0], s[0])
check('what to order', all(c in s[1] for c in ('Cordage Works:', '115.00', '420.50', 'Safe Seas Ltd:', '543.00')), s[1])
check('the totals', all(money(sum(cents(r, n) for r in rows)) in s[2] for n in ('NET', 'TAX', 'TOTAL')) and money(sum(cents(p, 'AMOUNT') for p in paid)) in s[2], s[2])
check('the totals of November', all(money(sum(cents(r, n) for r in rows if r['DAY'][4:6] == '11')) in s[2].split('Nov 2026')[1].split('\n')[0] for n in ('NET', 'TAX', 'TOTAL')), s[2])
new = table(f['PAYMENT.DBF'])[len(paid):]
check('the payments', [num(r, 'INVOICE', 'AMOUNT', 'HOW', 'DAY') for r in new] == [['1006', '509.00', 'Bank', '20261226'], ['1007', '100.00', 'Cash', '20261226'], ['1007', '-50.00', 'Other', '20261226']], new)
new = {r['NUMBER'].strip(): r['PAID'].strip() for r in table(f['INVOICE.DBF']) if r['KIND'] == 'I'}
check('paid', (new['1006'], new['1007'], new['1009']) == ('1009.00', '50.00', '0.00'), new)
new = table(f['CUSTOMER.DBF'])
check('who owes', (new[17]['OWES'].strip(), new[13]['OWES'].strip()) == ('0.00', '560.00'))
report = f['REPORT.TXT'].decode('cp437')
check('a list in a file: the last one only', 'All together' in report and '1,745.00' in report and 'Totals and GST' not in report, report)
s, f = shop('nopay', 'n' + begin + '{SRET}pp{SNAP}{RET}l{SNAP}{RET}os{SNAP}{RET}ws{SNAP}{RET}t{RET}{RET}s{SNAP}', examples)
check('nothing yet', 'Everything is paid' in s[0] and 'no payments yet' in s[1] and 'enough of everything' in s[2] and 'Together' in s[3] and 'Together' in s[4], s)
# files for the PC
import csv, io
def csv_of(d):
    assert d[-3:] == b'\r\n\x1a', d[-5:]
    return list(csv.reader(io.StringIO(d[:-1].decode('cp437'), newline='')))
plain = lambda r, names: [r[n].strip() for n in names]
tables = dict(now)
for drive in (), ('-1541',), ('-sd',):
    s, f = shop('pcfiles', begin + 'f{SNAP}a{RET}c{RET}i01/11/2026{RET}30/11/2026{RET}{SNAP}{RET}p01/11/2026{RET}{RET}{RET}an{SNAP}ay{SNAP}{RET}i01/01/2020{RET}02/01/2020{RET}{SNAP}{RET}l{SNAP}', kept, drive)
    check('the menu of the files', '(I)nvoices' in s[0] and 'Files for the PC' in s[0], s[0])
    for name, t in ('ARTICLES.CSV', 'article.dbf'), ('CUSTOMERS.CSV', 'customer.dbf'):
        rows_ = table(tables[t])
        check(name, csv_of(f[name]) == [plain(r, list(r)[1:]) for r in rows_], f[name][:300])
    names = ('NUMBER', 'DAY', 'CUSTNO', 'NAME', 'REF', 'NET', 'TAX', 'TOTAL', 'PAID', 'DUE')
    want = [plain(r, names) for r in table(tables['invoice.dbf']) if r['KIND'] == 'I' and not r['deleted'] and '20261101' <= r['DAY'] <= '20261130']
    check('INVOICES.CSV', want and csv_of(f['INVOICES.CSV']) == want and 'with %d lines' % len(want) in s[1], (s[1], f['INVOICES.CSV']))
    names = ('INVOICE', 'DAY', 'CUSTNO', 'NAME', 'AMOUNT', 'HOW')
    want = [plain(r, names) for r in table(tables['payment.dbf']) if '20261101' <= r['DAY'] <= '20261130']      # (it remembers the dates)
    check('PAYMENTS.CSV', want and csv_of(f['PAYMENTS.CSV']) == want, f['PAYMENTS.CSV'])
    check('replace it or not', '(F)iles' not in s[2] and '(I)nvoices' in s[2] and 'ARTICLES.CSV is on the disk' in s[3], s[2] + s[3])
    check('no invoices then', 'nothing between these dates' in s[4], s[4])
    check('back in the menu', '(E)xample, or empty' in s[5], s[5])
room = ('rest', bytes(254 * 254))
s, f = shop('pcfull', begin + 'fa{SNAP}{RET}c{SNAP}{RET}', kept + [room])
check('no room for a file', 'NOT WRITTEN: 72' in s[0] + s[1] and ('ARTICLES.CSV' in f) + ('CUSTOMERS.CSV' in f) < 2, s[0] + s[1])
s, f = shop('pcnone', 'n' + begin + '{SRET}fa{SNAP}{RET}i{RET}{RET}{SNAP}{RET}', examples)
check('nothing to write', 'nothing to write yet' in s[0] and 'nothing between' in s[1] and not any(n.endswith('.CSV') for n in f), s)
# ... and back into the shop. A code that is there twice, headings, a line without a code, several ways to write an amount
arts = b'code,description,unit,price,cost\r\nROPE08,"Rope 8 mm, new",,3.95,"1,20",999,5,"New Ropes Ltd",N\r\nnew1,Not this one,box,1\r\n,no code,,1\r\nNEW1,"6"" thing",box,"1,250.50",$700,12,3,Some One\r\nROPE0,Short code,m,99999999999,-5\r\n'
cust = b'1,Zed Marine,Zoe,1 Z St,Nelson,021,14,"likes, boats"\r\n77,KOWHAI SCHOOL,New Person\r\n,A new customer with a long nam,,,Town\r\n,A new customer with a long nax,,,Town2\r\n'
semi = b'ROPE12;Rope;m;1,50\r\n'
for drive in (), ('-sd',):
    s, f = shop('readin', begin + 'fnarts{RET}{SNAP}n{SNAP}narts{RET}y{SNAP}{RET}mcust{RET}{SNAP}y{SNAP}{RET}nsemi{RET}{SNAP}{RET}nnope{RET}{SNAP}{RET}l{SNAP}', kept + [('arts.csv', arts), ('cust.csv', cust), ('semi.csv', semi)], drive)
    check('what is in the file', '2 new, 1 there already, 3 lines left out' in s[0] and 'Rope 8 mm, new                        3.95' in s[0] and '1250.50' in s[0], s[0])
    check('ready', 'Ready: 3 articles' in s[2] and 'Ready: 4 customers' in s[4], s[2] + s[4])
    was, new = table(tables['article.dbf']), table(f['ARTICLE.DBF'])
    changed = [plain(r, list(r)[1:]) for r in new if r not in was]
    check('articles in', changed == [['ROPE08', 'Rope 8 mm, new', 'metre', '3.95', '1.20', '420.00', '5.00', 'New Ropes Ltd', 'F'], ['NEW1', '6" thing', 'box', '1250.50', '700.00', '12.00', '3.00', 'Some One', 'T'],
                                     ['ROPE0', 'Short code', 'm', '0.00', '0.00', '0.00', '0.00', '', 'T']] and len(new) == len(was) + 2, changed)
    was, new = table(tables['customer.dbf']), table(f['CUSTOMER.DBF'])
    changed = [plain(r, ('NUMBER', 'NAME', 'CONTACT', 'TOWN', 'DAYS', 'SINCE', 'OWES')) for r in new if r not in was]
    check('customers in', changed == [['10', 'Kowhai School', 'New Person', 'Thames 3500', '20', '20200803', '0.00'], ['25', 'Zed Marine', 'Zoe', 'Nelson', '14', '20261226', '0.00'],
                                      ['26', 'A new customer with a long nam', '', 'Town', '0', '20261226', '0.00'], ['27', 'A new customer with a long nax', '', 'Town2', '0', '20261226', '0.00']], changed)
    check('semicolons', 'not semicolons' in s[5], s[5])
    check('no such file', "NNOPE.CSV isn't" in s[6] or "NOPE.CSV isn't" in s[6], s[6])
    check('nothing left behind', not any('INCOMING' in n for n in f) and '(E)xample, or empty' in s[7], (list(f), s[7]))
    # what goes out can come in again: nothing changes
    s, f = shop('outin', begin + 'fa{RET}c{RET}narticles{RET}y{RET}mcustomers{RET}y{SNAP}{RET}', kept, drive)
    check('out and in again', all(table(f[n.upper()]) == table(tables[n]) for n in ('article.dbf', 'customer.dbf')) and 'Ready' in s[0], s[0])
many = b''.join(b',Customer %d,,Street %d,Town,021 555,14,A note\r\n' % (i, i) for i in range(1, 61))
s, f = shop('manyin', begin + 'fmmany{RET}y{SNAP}{RET}cf 59{RET}', kept + [('many.csv', many)])
new = table(f['CUSTOMER.DBF'])
check('sixty new customers', [int(r['NUMBER']) for r in new] == list(range(1, 85)) and new[-1]['NAME'].strip() == 'Customer 60', s[0])
s, f = shop('fullin', begin + 'fmmany{RET}y{SNAP}{RET}{SNAP}', kept + [('many.csv', many), ('rest', bytes(254 * 160))])
raw = f['CUSTOMER.DBF']
n, head, size = struct.unpack('<IHH', raw[4:12])        # (there can be a half record behind the last one: the next time it is written over)
new = table(raw[:head + n * size])
check('the disk gets full', 'Make room' in s[0] and 'INCOMING.DBF' not in f and new[:24] == table(tables['customer.dbf']) and [int(r['NUMBER']) for r in new] == list(range(1, n + 1)) and n > 30, (s, n))
s, f = shop('noexample', begin + 'eeyes{RET}{RET}n{SNAP}', kept + examples)
check('without the example', not any(n.startswith('EX') for n in f) and len(table(f['CUSTOMER.DBF'])) == 0, list(f))
# tools/files.py: the same files on the PC
import files as pc
check('to the PC', pc.to_pc('A.CSV', 'Müller\r\n'.encode('cp437') + b'\x1a') == b'\xef\xbb\xbfM\xc3\xbcller\r\n' and pc.to_pc('A.TXT', b'\xc3\xbc') == b'\xc3\xbc')
got = pc.to_disk('a.csv', 'A;"é; “x”";12,50;Ł€\n'.encode('utf-8-sig'))
check('to the disk', got == 'A,"é; ""x""","12,50",?EUR\r\n\x1a'.encode('cp437'), got)
got = [pc.short(n) for n in ('/x/Nieuwe prijzen 2027.csv', 'prices.csv', 'Café.txt')]
check('names for the disk', got == ['NIEUWE_PRIJZ.CSV', 'PRICES.CSV', 'CAF_.TXT'], got)
s, f = shop('oldshop', begin + 'pp{RET}{RET}{RET}bpp{RET}{RET}{RET}b{STOP}l{SNAP}', [k for k in kept if k[0] != 'payment.dbf'])
check('a disk from before there were payments', '1006' in s[0] and '509.00' in s[0], s[0])

s, f = shop('oldshop2', begin + 'qq{SNAP}', [k for k in kept if k[0] not in ('payment.dbf', 'invoice.dbf', 'line.dbf')])
check('a disk from before there were invoices', 'New (Q)uote' in s[0] and 'INVOICE.DBF' in f, s[0])
# On the disk of build.sh every program has its own files: a .KP file only works with the program that it was made for
names = []
for n in ('shop', 'people', 'goods', 'invoice', 'money', 'pcfiles'):
    c = ketch.Compiler(open(os.path.join(SHOP, n + '.prg')).read(), ketch.finder(os.path.join(SHOP, n + '.prg')), n.upper())
    c.compile()
    names += [p for p, _ in c.parts]
check('no file of the shop in two programs', len(names) == len(set(names)), sorted(names))
check('all of them on the disk', all(' %s ' % n.lower() in open(os.path.join(ROOT, 'build.sh')).read().replace(';', ' ') for n in names), names)

# ---- The game with the ship ----
GAME = os.path.join(ROOT, 'samples/trader/trader.prg')
trader = lambda name, keys, disk: play(name, open(GAME).read(), keys, disk, 'waits for a key', find=ketch.finder(GAME))
gold = lambda t: int(t.split('Gold ')[1].split()[0].replace(',', ''))
s, f = trader('trader', '{SNAP}h{SNAP} n{SNAP}b1{RET}{SNAP}s1{CLR}15{RET}{SNAP}t{SNAP}2' + '{RET}' * 3 + 'p{RET}{RET}{SNAP}k{SNAP}c{SNAP}s1{RET}t1{STOP}{RET}{RET}{STOP}{RET}yr{STOP}eyBob{RET}{SNAP} b{SNAP} ', [('x', b'x')])
price = int(s[2].split('Grain')[1].split()[0])
check('the title', '(N)ew voyage' in s[0] and '(C)ont' not in s[0] and 'How to play' in s[1])
check('buy', gold(s[3]) == 1000 - 40 * price and 'Hold 40/40' in s[3], s[3])
check('sell', gold(s[4]) == 1000 - 25 * price and 'Hold 25/40' in s[4], s[4])
check('the map', all(t in s[5] for t in ('Whitecliff', '4 days', '7 days')), s[5])
check('sail', 'Coral Bay' in s[6].split('\n')[0] and 'Day 1 of' not in s[6], s[6])
check('keep', '(C)ontinue' in s[7] and len(table(f['VOYAGE.DBF'])) == 1, s[7])
check('go on', s[8].split('\n')[:15] == s[6].split('\n')[:15], (s[6], s[8]))
check('the best', 'Bob' in s[9] and 'Bob' in s[10], s[9:])
mem = open(os.path.join(run.OUT, 'trader.1'), 'rb').read()
check('the sprite', mem[65536 + 0x15] == 3 and mem[0xcff8] == 253 and any(mem[0xff40:0xff7f]))
check('the ship begins at the left, and at the harbour', mem[65536] < 30, mem[65536])
mem = open(os.path.join(run.OUT, 'trader.6'), 'rb').read()
check('the ship is at Port Ashby', (mem[65536], mem[65537]) == (8 * 4 - 4 + 24, 4 * 8 - 18 + 50), (mem[65536], mem[65537]))
t, g = trader('trader3', 'nb1{RET}b2{SNAP}s2{SNAP}s1{RET}yr{SNAP}n{SNAP}{STOP}mb4000{RET}b{SNAP}{STOP}b6{STOP}{SNAP}', [('x', b'x')])
check('why not', all(a in b for a, b in zip(('hold is full', 'no salt on board', 'No need', 'Not enough gold', 'No more than', 'Press the letter'), t)), t)
points = [r['POINTS'].strip() for r in table(f['BEST.DBF'])]
def full(n):
    head = f['BEST.DBF'][:struct.unpack('<H', f['BEST.DBF'][8:10])[0]]
    return head[:4] + struct.pack('<I', n) + head[8:] + b''.join(b' %9d' % (i * 1000 - 500) + (b'Captain %d' % i).ljust(20) + b'Palm Cove  ' for i in range(1, n + 1)) + b'\x1a'
s, f = trader('trader2', 'b{SNAP} neyNew one{RET}{SNAP}', [('best.dbf', full(10))])
names = [r['CAPTAIN'].strip() for r in table(f['BEST.DBF'])]
check('ten in the list', s[0].index('Captain 10') < s[0].index('Captain 9 ') < s[0].index('Captain 1 ') and 'Captain 1 ' in s[0], s[0])
check('an eleventh takes the place of the last one', len(names) == 10 and ('New one' in names) != ('Captain 1' in names), (names, s[1]))

# ---- Falling letters ----
FALL = os.path.join(ROOT, 'samples/letters/letters.prg')
words = open(os.path.join(ROOT, 'samples/letters/words.dbf'), 'rb').read()
check('the words', all(4 < len(r['WORD'].strip()) < 8 and r['WORD'].strip().isalpha() for r in table(words)))
for level in '', 'l':
    s, f = play('letters%s' % level, open(FALL).read(), level + '{SNAP}s{SNAP} {SNAP}{RET}' + ' {RET}' * 4 + '{SNAP}{RET}{SNAP}', [('words.dbf', words)], 'waits for a key', ('-held', '60'), ketch.finder(FALL))
    check('the title of the letters', all(t in s[0] for t in ('(P)layers: 1', '(L)evel: %d' % (len(level) + 1), '(S)tart', '(H)ow to play')), s[0])
    word = s[1].split('\n')[3][46:].replace(' ', '')
    check('a word', word in [r['WORD'].strip() for r in table(words)], s[1])
    done = [l[46:].replace(' ', '') for l in s[2].split('\n') if l[46:].replace(' ', '') == word]
    check('a round: the word, and one who has it', len(done) == 2 and 'has the word!' in s[2], s[2])
    points = lambda who: int([l for l in s[2].split('\n') if who in l[46:]][0].split()[-1])
    have = [l[46:].replace(' ', '') for l in s[2].split('\n')]
    win = 'The computer' if 'The computer has' in s[2] else 'Player 1'
    check('the points of a round', points(win) >= 100 + sum(ord(c) - 64 for c in word) - 26 * bool(level), s[2])
    check('the end', 'wins!' in s[3] and 'Best of today' in s[4], s[3:])

s, f = play('letters2', open(FALL).read(), 'h{SNAP} p{SNAP}q  ', [('words.dbf', words)], find=ketch.finder(FALL))
check('how to play', 'How to play' in s[0] and '(P)layers: 2' not in s[0] and '(P)layers: ' in s[1], s)

on_disk = open(os.path.join(ROOT, 'build.sh')).read().replace(';', ' ')
for g in GAME, FALL:
    c = ketch.Compiler(open(g).read(), ketch.finder(g), os.path.basename(g)[:-4].upper())
    c.compile()
    check('all files of the game on its disk', c.game and all(' %s ' % n.lower() in on_disk for n, _ in c.parts), [n for n, _ in c.parts])

# ---- MOVESPRITE(): the same places as SPRITE(), in the arrays and in the VIC ----
s, f = play('movesprite', """LOCAL x[2], y[2], u[2], v[2], e[3], i, k, t, r[5], bad := 0, n := 0
CLEAR
SHAPE(1)
SHAPE(1, 1, "###")
FOR i = -62 TO 330 STEP 14
   FOR k = -46 TO 214 STEP 20
      SPRITE(3, i, k, 5)
      SPRITE(4, 330 - i, k + 1, 5)
      FOR t = 1 TO 5
         r[t] = PEEK(IIF(t < 5, 53251 + t, 53264))
      NEXT
      SPRITE(3, 77, 77)
      SPRITE(4, 277, 77)
      x[1] = i - 5
      u[1] = 5
      y[1] = k + 3
      v[1] = -3
      x[2] = 630 - i
      u[2] = -300
      y[2] = k + 1
      v[2] = 0
      MOVESPRITE(x, y, u, v, 3)
      n = n + 1
      FOR t = 1 TO 5
         bad = bad + IIF(r[t] = PEEK(IIF(t < 5, 53251 + t, 53264)), 0, 1)
      NEXT
      bad = bad + IIF(x[1] = i .AND. y[1] = k .AND. x[2] = 330 - i .AND. y[2] = k + 1, 0, 1)
   NEXT
NEXT
? n, bad, x[1] / 2
""" + ''.join('BEGIN SEQUENCE\n   %s\n   ? "fine"\nRECOVER\n   ? MESSAGE()\nEND\n' % c for c in ('MOVESPRITE(x, y, u, v, 7)', 'MOVESPRITE(x, y, u, v, 8)', 'MOVESPRITE(x, y, u, e)', 'MOVESPRITE(x, y, u, 5)',
            'u[1] = 0.5\n   MOVESPRITE(x, y, u, v)', 'u[1] = "a"\n   MOVESPRITE(x, y, u, v)')) + 'WAIT ""\n', '{SNAP}  ', disk)
got = s[0].split('\n')
check('MOVESPRITE() and SPRITE()', got[1].split() == ['406', '0', '165.00'], s[0])
check('mistakes with MOVESPRITE()', [l.strip() for l in got[2:8]] == ['fine'] + ['wrong arguments'] * 5, s[0])

# ---- The balls: after a while all five are still on the screen, and not where they began ----
s, f = play('bounce', open(os.path.join(ROOT, 'samples/bounce.prg')).read(), '', disk, 'too long', ('-max', '30'))
m = open(os.path.join(run.OUT, 'bounce.mem'), 'rb').read()
at = [(m[65536 + i * 2] + (m[65552] >> i & 1) * 256 - 24, m[65537 + i * 2] - 50) for i in range(5)]
check('the balls', m[65536 + 0x15] == 31 and all(0 <= x <= 312 and 0 <= y <= 193 for x, y in at) and at != [(i * 50, i * 30) for i in range(1, 6)], at)

# ---- WAITSCREEN(): 100 times is 100 pictures, 2 seconds. A function of the program with that name goes first ----
s, f = play('waitscreen', """LOCAL t, i
t = SECONDS()
FOR i = 1 TO 100
   WAITSCREEN()
   x = SECONDS()
   DO WHILE SECONDS() = x
   ENDDO
NEXT
@ 0, 0 SAY SECONDS() - t
@ 1, 0 SAY WAITSCREEN()
WAIT ""
""", '{SNAP}  ', disk)
got = s[0].split('\n')
check('WAITSCREEN()', 1.95 < float(got[0]) < 2.1 and got[1].strip() == '0', s[0])
s, f = play('waitown', '? WAITSCREEN(4)\nWAIT ""\nRETURN\nFUNCTION WaitScreen(n)\nRETURN n * 2\n', '{SNAP}  ', disk)
check('a WAITSCREEN() of the program itself', '8' in s[0], s[0])

# ---- Cargo Cove. (In the simulator sprites never touch: so nobody is caught here) ----
COVE = os.path.join(ROOT, 'samples/cargo/cargo.prg')
s, f = play('cargo', open(COVE).read(), '{SNAP} {SNAP}{RET}{SNAP}q ', None, more=('-held', '63'), find=ketch.finder(COVE))
check('the title of the cargo', 'a bomb: 50 points' in s[0] and 'Best of today' not in s[0], s[0])
check('RUN/STOP ends the voyage', 'GAME OVER' in s[1] and '0 points, level 1' in s[1] and open(os.path.join(run.OUT, 'cargo.2'), 'rb').read()[0xcc00:0xcc00 + 1000].count(0xa6) == 16 and 'Boats 3' in s[1], s[1])
check('and back to the title', 'Collect all the cargo' in s[2], s[2])
s, f = play('cargo3', open(COVE).read(), '{SNAP}m{SNAP} {SNAP}{RET}q ', None, more=('-held', '63'), find=ketch.finder(COVE))
check('M chooses the sea', 'M: the same sea' in s[0] and 'M: a new sea' in s[1], s[:2])
play('cargo2', open(COVE).read(), ' ', None, 'too long', ('-held', '9', '-max', '40'), ketch.finder(COVE))      # W: up, three crossings
m = open(os.path.join(run.OUT, 'cargo2.mem'), 'rb').read()
at = [(m[65536 + i * 2] + (m[65552] >> i & 1) * 256 - 24, m[65537 + i * 2] - 50) for i in range(5)]
sea = lambda x, y: all(m[0xcc00 + b // 8 * 40 + a // 8] & 15 == 6 for a in (x, x + 15) for b in (y, y + 15))
check('the boat has sailed up and has three crates', at[0] == (152, 16) and screen.text(m).split()[:2] == ['Score', '30'], (at, screen.text(m)[:80]))
check('everybody is on the water', all(sea(x, y) for x, y in at), at)
new = open(os.path.join(run.OUT, 'cargo3.3'), 'rb').read()[0xcc00:0xcc00 + 1000]
way = {(x, y): [(x + a, y + b) for a, b, at in ((0, -1, -40), (-1, 0, -1), (0, 1, 80), (1, 0, 2)) if new[(y * 3 + 2) * 40 + x * 3 + 1 + at] == 22] for x in range(13) for y in range(2)}
check('a new sea: another one, and two ways out of every crossing', new[40:9 * 40] != m[0xcc00 + 40:0xcc00 + 9 * 40] and all(len(w) != 1 for w in way.values()), way)

# ---- GLIDE() ----
s, f = play('glide', '''LOCAL l[3], c[3], y[3], e
l[1] = "A"
l[2] = "B"
l[3] = "C"
c[1] = 10
c[2] = 20
c[3] = 78
y[1] = 6
y[2] = 0
y[3] = 88
CLEAR
GLIDE(l, c, y, 0, 200)
GLIDE(l, c, y, 3, 200)
WAIT ""
GLIDE(l, c, y, 2, 100)
@ 20, 0 SAY y[1]
@ 21, 0 SAY y[2]
@ 22, 0 SAY y[3]
WAIT ""
BEGIN SEQUENCE
   GLIDE(l, c, e, 2, 100)
RECOVER
   @ 23, 0 SAY MESSAGE()
END
WAIT ""
''', '{SNAP} {SNAP} {SNAP}  ', disk)
dots = lambda i, col: [y for m in [open(os.path.join(run.OUT, 'glide.%d' % i), 'rb').read()] for y in range(150) if m[0xe000 + y // 8 * 320 + col * 4 + y % 8]]
check('the tiles', (dots(1, 10), dots(1, 20), dots(1, 78)) == (list(range(9, 17)), [], list(range(91, 99))), (dots(1, 10), dots(1, 78)))
check('further, and one at the bottom', (dots(2, 10), dots(2, 78)) == (list(range(11, 19)), []), (dots(2, 10), dots(2, 78)))
check('the lines', [l.strip() for l in s[1].split('\n')[20:23]] == ['11', '0', '0'], s[1])
check('no array', 'wrong type' in s[2], s[2])

# ---- KETCH.GAME: sprites, lines, joystick, sound ----
s, f = play('graphics', """LOCAL i
CLEAR
SHAPE(1)
SHAPE(1, 1, "########################")
SHAPE(1, 2, "#......................##......................#")
SHAPE(2)
SHAPE(2, 1, "#")
SHAPE(2, 21, "                       #")
SPRITE(1, 100, 50, 7)
SPRITE(2, 100, 90, 2, 2)
SPRITE(3, 240, 90, 5, 1, 2)
SPRITE(4, -10, 150, 3)
SPRITE(5, 400, 100, 3)
SPRITE(6, 300, 100, 3)
SPRITE(6)
?? HIT(1, 2), HIT(1, 5), HIT(5, 5), HIT(4, 4), HIT(6, 6)
SPRITE(2, 120, 52)
?? "", HIT(1, 2)
SPRITE(2, 100, 52)
?? "", HIT(1, 2)
SPRITE(2, 90, 40)
?? "", HIT(1, 2)
SPRITE(2, 77, 30)
?? "", HIT(2, 1)
SPRITE(2, 77, 29.7)
?? "", HIT(2, 1)
SPRITE(2, 280, 131)
?? "", HIT(2, 3)
SPRITE(2, 280, 132)
?? "", HIT(3, 2)
WAIT ""
USE customer
? "x"
WAIT ""
CLEAR
LINE(0, 199, 319, 199)
LINE(-50, 100, 400, 120)
LINE(200, 300, 200, -20)
PLOT(7, 60)
PLOT(8, 61)
PLOT(9, 61)
PLOT(9, 61, 0)
PLOT(10, 61, 2)
PLOT(11, 61)
PLOT(11, 61, 2)
PLOT(320, 10)
PLOT(-1, 10)
PLOT(10, 200)
SET COLOR TO GR+/B
LINE(250, 60, 300, 60)
SOUND(440, 9)
SOUND(1000, 40, "N", 3)
WAIT ""
""", '{SNAP} {SNAP} {SNAP}  ', disk)
def mem(name, i):
    d = open(os.path.join(run.OUT, '%s.%d' % (name, i)), 'rb').read()
    return d[:65536], d[65536:]
m, io = mem('graphics', 1)
check('hits', s[0].split() == '.F. .F. .F. .T. .F. .F. .T. .F. .T. .F. .T. .F.'.split(), s[0])
check('the sprites', (io[0x15], io[0x10], io[0x17], io[0x1d]) == (0b11111, 0b110110, 0b100, 0b100) and list(m[0xcff8:0xcffd]) == [253, 254, 253, 253, 253], (io[:0x2f], m[0xcff8:0xd000]))
check('their places', (io[0], io[1], io[4], io[5], io[9]) == (124, 100, 8, 140, 0) and [c & 15 for c in io[0x27:0x2c]] == [7, 2, 5, 3, 3], io[:0x2f])
check('the pictures', m[0xff40:0xff4c] == b'\xff\xff\xff\x80\0\1\x80\0\1\0\0\0' and m[0xff80:0xffbf] == b'\x80' + bytes(61) + b'\1', m[0xff40:0xffbf])
check('no sprites after the drive has worked', mem('graphics', 2)[1][0x15] == 0)
m, io = mem('graphics', 3)
dot = lambda x, y: m[0xe000 + y // 8 * 320 + x // 8 * 8 + y % 8] >> (7 - x % 8) & 1
check('lines', all(dot(x, 199) for x in range(320)) and all(dot(200, y) for y in range(200)) and all(dot(x, 60) for x in range(250, 301)) and not dot(249, 60) and not dot(301, 60))
check('a line from outside to outside', all(dot(x, round(100 + (x + 50) * 20 / 450 + d)) for x in range(0, 320, 7) for d in (0,)) or all(any(dot(x, 100 + (x + 50) * 20 // 450 + d) for d in (0, 1)) for x in range(320)))
check('points', [dot(x, y) for x, y in ((7, 60), (8, 61), (9, 61), (10, 61), (11, 61), (0, 10), (319, 10), (319, 9), (0, 11))] == [1, 1, 0, 1, 0, 0, 0, 0, 0])
check('their colours', m[0xcc00 + 7 * 40 + 32] == 0x76 and m[0xcc00 + 7 * 40 + 30] == 0x16, hex(m[0xcc00 + 7 * 40 + 32]))
check('sounds', (io[0x400] | io[0x401] << 8, io[0x404], io[0x405]) == (440 * 17 + 13, 17, 9) and (io[0x40e] | io[0x40f] << 8, io[0x412], io[0x413]) == (17031, 129, 11), io[0x400:0x419])

ways = """@ 0, 0 SAY JOY(1, "X")
@ 1, 0 SAY JOY(1, "Y")
@ 2, 0 SAY JOY(1, "F")
@ 3, 0 SAY JOY(2, "x")
@ 4, 0 SAY JOY(2, "y")
@ 5, 0 SAY JOY(2, "f")
@ 6, 0 SAY JOY(0, "X")
@ 7, 0 SAY JOY(0, "Y")
@ 8, 0 SAY JOY(0, "F")
WAIT ""
"""
for more, want in (((), '0 0 .F. 0 0 .F. 0 0 .F.'), (('-stick', '107', '-stick1', '245'), '1 1 .F. -1 0 .T. 0 0 .F.'), (('-held', '10', '-held2', '60'), '0 0 .F. 0 0 .F. -1 0 .T.'),
                   (('-held', '18', '-held2', '9'), '0 0 .F. 0 0 .F. 1 -1 .F.'), (('-held', '2', '-held2', '7'), '0 0 .F. 0 0 .F. 1 1 .F.'), (('-held', '2', '-held2', '15'), '0 0 .F. 0 0 .F. -1 0 .F.'),
                   (('-held', '7', '-held2', '52'), '0 0 .F. 0 0 .F. 0 -1 .F.')):
    s, f = play('joy', ways, '{SNAP}  ', disk, more=more)
    check('joystick and keys %s' % (more,), s[0].split() == want.split(), s[0].split())
s, f = play('gamebad', ''.join('BEGIN SEQUENCE\n   %s\nRECOVER\n   ? MESSAGE()\nEND\n' % c for c in ('SPRITE(9)', 'SPRITE(1, 2)', 'SPRITE(1, 2, 3, 4, 3)', 'SHAPE(3)', 'SHAPE(1, 22, "x")', 'SHAPE(1, 21, SPACE(25))',
            'JOY(3, "X")', 'JOY(2, "Q")', 'SOUND(1, 2, "Z")', 'SOUND(1, 2, "T", 4)', 'HIT(1, 0)', 'LINE(0, 0, 1, 1, 3)', 'LINE(0, 0, 9999, 1)', 'SHAPE(1, 1, 5)', 'SPRITE("a")')) + 'WAIT ""\n', '{SNAP}  ', disk)
check('mistakes with the graphics', s[0].count('wrong arguments') == 12 and s[0].count('not on the screen') == 1 and s[0].count('wrong type') == 2, s[0])

# ---- A packed program: it unpacks itself, and can be RUN again ----
import squeeze
for size in 40, 3000, 7000:
    text = '? "Hello from a packed program"\n' + ''.join('x = "ab%dxyz"\n' % (i * 7919) for i in range(size // 35))
    raw = ketch.join_runtime(ketch.Compiler(text + '? "the end"\nWAIT ""\n').compile(), run.build())[0]
    small = squeeze.squeeze(raw)
    check('packed', small and len(small) < len(raw) * 0.85, (len(raw), small and len(small)))
    name = os.path.join(run.OUT, 'packed')
    open(name + '.prg', 'wb').write(small)
    r = subprocess.run([run.C64, name + '.prg', '-', '{SNAP}   {SNAP}   ', name, '-again'], capture_output=True)
    for i in 1, 2:
        text = screen.text(open('%s.%d' % (name, i), 'rb').read())
        check('a packed program, time %d' % i, 'Hello from a packed program' in text and 'the end' in text, text)
data = bytes(range(256)) * 3 + b'a' * 1000 + os.urandom(3000) + b'abc' * 250
check('what is packed comes back', squeeze.unpack(squeeze.write(data, squeeze.parse(data)))[0] == data)
# (the longest piece, by hand: looking for it in thousands of equal letters takes a minute)
check('the longest piece', squeeze.unpack(squeeze.write(b'a' * 5000, [('b', 1), (1, 4096), (1, 903)]))[0] == b'a' * 5000)

# ---- SET COLOR leaves the border alone, unless it names one ----
s, f = play('border', '''SET COLOR TO W+/N, N/W, G
SET COLOR TO GR+/R
WAIT ""
SET COLOR TO
WAIT ""
''', '{SNAP} {SNAP}  ', None)
check('the border', [open(os.path.join(run.OUT, 'border.%d' % i), 'rb').read()[65536 + 0x20] & 15 for i in (1, 2)] == [5, 6])

# ---- PROMPT: (C)ustomers, a figure, an empty one ----
s, f = play('brackets', '''FOR i = 1 TO 4
   @ 5, 5 PROMPT "(Y)es"
   @ 6, 5 PROMPT "(N)o"
   @ 7, 5 PROMPT "3 Three"
   @ 8, 5 PROMPT ""
   @ 9, 5 PROMPT "Quit"
   MENU TO c
   @ 10 + i, 5 SAY c
NEXT
WAIT ""
''', 'xn(3q{UP}{RET}{SNAP}  ', None)
check('a letter in brackets', [l.strip() for l in s[0].split('\n')[11:15]] == ['2', '3', '5', '4'], s[0])

# ---- GETs on elements of an array ----
s, f = play('getarray', '''LOCAL a[3], i
DECLARE t[2]
FOR i = 1 TO 3
   a[i] = i
NEXT
t[2] = "abc"
FOR i = 1 TO 3
   @ i, 2 SAY "Nr" GET a[i] PICTURE "999" RANGE i, 100 VALID a[3] <> 50
NEXT
@ 5, 2 GET t[2] PICTURE "@!"
READ
? a[1], a[2], a[3], t[2], i
DO Again WITH a
? a[2]
WAIT ""

PROCEDURE Again(list)
   LOCAL own[2]
   own[1] = 5
   @ 7, 2 GET own[1]
   @ 8, 2 GET list[2]
   READ
   ? own[1]
''', '7{RET}101{RET}{SNAP} 22{RET}50{RET}51{RET}xy{RET}{SNAP}8{RET}9{RET}{SNAP}  ', disk)
check('RANGE of an element', 'Range: 4 to 100' in s[0], s[0])
check('elements typed', '7 22 51 XYC 4' in ' '.join(s[1].split()), s[1])
check('elements of the caller', s[2].split()[-2:] == ['8', '9'], s[2])

# ---- LOCAL and STATIC in GET, VALID, MENU TO, and with the scopes ----
s, f = play('locals', '''USE customer
DO Form WITH 7
READ
? "nothing left", LASTKEY()
DO Choose
DO Totals WITH "Smith"
WAIT ""

PROCEDURE Form(low)
    LOCAL price := 5, note := SPACE(5), tries := 0
    @ 1, 2 SAY "Price" GET price PICTURE "999" RANGE low, 100 VALID Check(price, @tries) .AND. tries < 9
    @ 2, 2 SAY "Note" GET note
    DO ReadIt
    ? price, note, tries
    @ 6, 2 GET price

PROCEDURE ReadIt
    LOCAL low := 90, price := 91, note := 92, tries := 93
    READ
    ? low, price, note, tries

FUNCTION Check(price, tries)
    STATIC n := 0
    LOCAL low := 1
    n = n + 1
    tries = n
    RETURN price <> 50

PROCEDURE Choose
    LOCAL choice := 2
    @ 10, 2 PROMPT "First"
    @ 11, 2 PROMPT "Second"
    @ 12, 2 PROMPT "Third"
    MENU TO choice
    ? choice
    @ 14, 2 PROMPT "Fourth"
    @ 15, 2 PROMPT "Fifth"
    MENU TO other
    ? other

PROCEDURE Totals(who)
    LOCAL n, total, low := 1000
    COUNT TO n FOR balance > low
    SUM balance TO total FOR lastname = who
    ? n, total
''', '3{RET}{SNAP} 50{RET}60{RET}ab{RET}{SNAP}{RET}{DOWN}{RET}{SNAP}  ', disk)
check('RANGE with a LOCAL', 'Range: 7 to 100' in s[0], s[0])
words = ' '.join(s[1].split()) + ' / ' + ' '.join(s[2].split())
check('own LOCALs in READ', '90 91 92 93 60 ab 2' in words, words)
check('GETs of a procedure that has ended', 'nothing left 13' in words, words)
check('MENU TO', 'Third 2 ' in words and 'Fifth 2 ' in words, words)
check('COUNT and SUM', '%d %.2f' % (sum(b > 1000 for b in v), sum(b for b, r in zip(v, old) if r['LASTNAME'].strip() == 'Smith')) in words, words)

# ---- A file of the program that isn't on the disk, or belongs to another version of it ----
def one(name):
    return '? "in the file"' if name == 'PIECE' else None


s, f = play('missing', 'USE customer\nREPLACE city WITH "Here"\n? "before"\nDO piece', '{SNAP} ', disk, find=one)
check('in the file', 'in the file' in s[0], s[0])
other = ketch.Compiler('DO piece\n? 1', one)
other.compile()
c = ketch.Compiler('USE customer\n? "before"\n\nDO piece', one)
p = c.compile()
text, how = run.run_pcode('missing', p, '-dTEXT_ONLY', disk=disk + c.parts[:1])
check('line numbers from the disk', 'Error in line 4: A file of the program' in text, text)
for what, more in ('not there', []), ('of another one', other.parts):
    c = ketch.Compiler('USE customer\nREPLACE city WITH "Here"\n? "before"\nDO piece', one)
    text, how = run.run_pcode('missing', c.compile(), '-dTEXT_ONLY', disk=disk + more)
    check(what, 'Error in place ' in text and ': A file of the program' in text and how.startswith('back'), text + how)
    check(what + ': saved', table(files(os.path.join(run.OUT, 'missing.d64'))['CUSTOMER.DBF'])[0]['CITY'].strip() == 'Here')

# ---- The sample with two tables ----
for drive in [], ['-sd']:
    s, f = play('orders', open(os.path.join(ROOT, 'samples/orders.prg')).read(), '{SNAP} {SNAP}  ',
                [('customer.dbf', run.shorten.first(sample, 20)), ('orders.dbf', orders)], more=drive)
    rows = table(orders)
    first = {r['LASTNAME']: r for r in reversed(old[:20])}
    check('every order has its customer', all(first[r['NAME']]['CITY'].strip() in l and first[r['NAME']]['FIRSTNAME'].strip() in l
          for r, l in zip(rows, s[0].split('\n')[3:22])), s[0])
    still = [round(float(r['AMOUNT']) * 100) for r in rows if r['PAID'] == 'F']
    check('totals', 'Total {:9,.2f}, still open {:9,.2f}'.format(sum(float(r['AMOUNT']) for r in rows), sum(still) / 100) in s[1], s[1])
    smith = sum(float(r['AMOUNT']) for r in rows if r['PAID'] == 'F' and r['NAME'].strip() == 'Smith')
    check('open for each customer', ('Smith            {:8,.2f}').format(smith) in s[1], s[1])
    check('nothing changed', f['ORDERS.DBF'] == orders)

# ---- Printing: no printer, a file without a table, a full disk ----
source = '''USE customer
REPLACE city WITH "Here"
? ISPRINTER()
SET PRINT ON
? "lost"
? "not reached"
'''
s, f = play('noprinter', source, '{SNAP} ', disk, more=('-noprinter',))
check('no printer', '.F.' in s[0] and 'Error in line 5: no printer' in s[0], s[0])
check('no printer: saved', table(f['CUSTOMER.DBF'])[0]['CITY'].strip() == 'Here')
s, f = play('printfile', '''SET PRINTER TO list
SET CONSOLE OFF
SET PRINT ON
? "M" + CHR(129) + "ller", CHR(196) + CHR(179), REPLICATE("x", 200)
?
EJECT
? "two"
SET PRINTER TO ("other.txt")
?? "other"
QUIT
''', ' ', [('list.prn', b'old')])
check('printer file', f['LIST.PRN'].decode() == '\r\nM\u00fcller \u2500\u2502 ' + 'x' * 150 + '\r\n\f\r\ntwo\r\n' and f['OTHER.TXT'] == b'other\r\n', f['LIST.PRN'])
s, f = play('printer', open(os.path.join(ROOT, 'tests/prg/printer.prg')).read(), ' ', disk)
l = paper('printer').split('\n')
check('on paper', l[0] == ' ' and l[1] == 'Both         12          3.50 more' and l[2] == 'only on paper 25/12/2026 .T.' and l[5] == '  before  five' and l[7] == '1,234.50'
      and l[67] == 'next page' and len(l) == 133 and ''.join(l[8:67] + l[68:]) == '', l)
s, f = play('lead', '''x = ISPRINTER() .AND. ISPRINTER()
SET DEVICE TO PRINT
@ 0, 0 SAY "at the edge"
@ 1, 3 SAY "second"
x = ISPRINTER()
@ 2, 2 SAY "third"
@ 0, 0 SAY "page 2"
EJECT
''', ' ', disk)
check('ISPRINTER() leaves no mark', paper('lead') == ' \nat the edge\n   second\n  third' + '\n' * 63 + 'page 2' + '\n' * 66, paper('lead').split('\n'))
s, f = play('printfull', '''SET PRINTER TO list
SET CONSOLE OFF
SET PRINT ON
FOR i = 1 TO 200
   ? REPLICATE("x", 80)
NEXT
SET PRINTER TO
''', '{SNAP} ', [('fill', bytes(254 * 561))])
check('disk full', '72,DISK FULL' in s[0], s[0])

# ---- Jumping in a table on a 1541: seconds, not minutes ----
big = run.shorten.first(open(os.path.join(ROOT, 'samples/big.dbf'), 'rb').read(), 1000)
text, how = run.run_pcode('jump', ketch.Compiler('''USE big
INDEX ON UPPER(name) TO names
SET ORDER TO 0
GO 900
t = SECONDS()
GO 500
? RECNO(), name, SECONDS() - t
SET ORDER TO 1
SEEK "JONES"
FOR i = 1 TO 4
   t = SECONDS()
   SEEK SUBSTR("SMITHJONESWILSOBROWN", i * 5 - 4, 5)
   ? RECNO(), name, SECONDS() - t
NEXT
''').compile(), '-dTEXT_ONLY', disk=[('big.dbf', big)], more=('-1541', '-max', '9000'))
rows = table(big)
got = [l.split() for l in text.split('\n') if l.strip()[:1].isdigit()]
# (with the index on the disk, two tables and a file for the printer: more files than a 1541 can have open must not happen)
s, f = play('printbig', '''USE big INDEX names
SELECT 2
USE customer
SET PRINTER TO list
SET CONSOLE OFF
SET PRINT ON
DO WHILE RECNO() <= 6
   SELECT big
   SEEK UPPER(customer->lastname)
   ? RECNO(), name, customer->lastname
   REPLACE name WITH "Z" FOR RECNO() = customer->(RECNO()) .AND. .F.
   SELECT customer
   REPLACE city WITH "printed"
   COMMIT
   SKIP
ENDDO
'''.replace('   REPLACE name WITH "Z" FOR RECNO() = customer->(RECNO()) .AND. .F.\n', ''), ' ', [(n.lower(), d) for n, d in files(os.path.join(run.OUT, 'jump.d64')).items() if n[:5] != 'KETCH'] + disk, more=('-1541', '-max', '9000'))
p = [l.split() for l in f['LIST.PRN'].decode('utf-8').split('\r\n')[1:-1]]
check('printing with big tables', len(p) == 6 and all(a[-1] == r['LASTNAME'].strip() for a, r in zip(p, old))
      and all(int(a[0]) > 1000 or rows[int(a[0]) - 1]['NAME'].strip().upper().startswith(a[-1].upper()) for a in p), p)
check('and saving', [r['CITY'].strip() for r in table(f['CUSTOMER.DBF'])[:7]] == ['printed'] * 6 + [old[6]['CITY'].strip()])
check('jumps right', len(got) == 5 and all(' '.join(l[1:-1]) == rows[int(l[0]) - 1]['NAME'].strip() for l in got)
      and [l[1].upper().strip(',') for l in got[1:]] == ['SMITH', 'JONES', 'WILSON', 'BROWN'], text + how)
check('jumps quickly', len(got) == 5 and float(got[0][-1]) < 3 and all(float(l[-1]) < 12 for l in got), text)

# ---- SET KEY: help and filling in, in a form; a key that calls itself for ever is an error, not a crash ----
s, f = play('setkey', '''LOCAL i, first := SPACE(8)
PRIVATE city := SPACE(12)
SET KEY 28 TO Help
SET KEY -2 TO Fill
@ 5, 5 GET first
@ 6, 5 GET city VALID Good()
READ
@ 10, 0 SAY first + "|" + city + "|"
@ 12, 5 PROMPT "One"
@ 13, 5 PROMPT "Two"
MENU TO i
@ 15, 0 SAY STR(i, 3)
SET KEY 35 TO Again
WAIT "now"
PROCEDURE Help
PARAMETERS p, l, v
@ 20, 0 SAY "Help: " + v + "."
PROCEDURE Fill
city = "Kerikeri"
KEYBOARD CHR(13)
FUNCTION Good
RETURN LEN(TRIM(city)) > 0
PROCEDURE Again
KEYBOARD "#"
WAIT "more"
''', 'Jo{F1}{SNAP}e{RET}{RET}{F1}{SNAP}{F3}{SNAP}{DOWN}{F1}{SNAP}{RET}{SNAP}#{SNAP} ', None)
check('help in a field', 'Jo' in s[0] and 'Help: FIRST.' in s[0], s[0])
check('the next field', 'Joe' in s[1] and 'Help: CITY.' in s[1], s[1])
check('filled in', 'Joe     |Kerikeri|' in s[2], s[2])
check('in a menu', 'Help: .' in s[3] and '  2' in s[4], s[4])
check('for ever', 'too many calls' in s[5], s[5])

# ---- The game: the hint and a guess in the middle always find it in 7 turns ----
source = open(os.path.join(ROOT, 'samples/guess.prg')).read()
s, f = play('guess', source, '50{RET}{F1}{SNAP}0{RET} {SNAP}{STOP}n ', [])
hint = re.search(r'It is from (\d+) to (\d+)', s[0])
check('a hint', ('50 is too' in s[0] and hint and (hint[1] == '51' or hint[2] == '49')) or 'Yes!' in s[0], s[0])
check('range', 'Range: 1 to 100' in s[1] or 'Your guess   0' not in s[1], s[1])

# ---- Making, copying and appending on two kinds of drive; an error or a full disk must not cost a record ----
text = '''SET DELETED ON
CREATE TABLE new (lastname C(20), balance N(9, 2), since C(10), active L)
APPEND FROM customer FOR country = "Canada"
APPEND BLANK
REPLACE lastname WITH "Mine", balance WITH -1.5
APPEND FROM customer NEXT 3
COPY TO part FIELDS lastname, balance FOR balance > 1000
USE part
? "part", LASTREC()
USE customer
INDEX ON UPPER(lastname) TO name
COPY TO sorted
ERASE name.64x
'''
canada = [r for r in old if r['COUNTRY'].strip() == 'Canada']
for more in ('-1541',), ('-sd',):
    s, f = play('making', text.replace('ERASE name.64x', 'CLOSE INDEX\nERASE name.64x'), ' ', disk, more=more)
    new = table(f['NEW.DBF'])
    want = [r['LASTNAME'].strip() for r in canada] + ['Mine'] + [r['LASTNAME'].strip() for r in old[:3]]
    check('appended ' + more[0], [r['LASTNAME'].strip() for r in new] == want, [r['LASTNAME'] for r in new])
    check('values', cents(new[0], 'BALANCE') == cents(canada[0], 'BALANCE') and new[0]['SINCE'] == '%s/%s/%s' % (canada[0]['SINCE'][6:], canada[0]['SINCE'][4:6], canada[0]['SINCE'][:4])
          and new[0]['ACTIVE'] == canada[0]['ACTIVE'] and new[len(canada)]['BALANCE'].strip() == '-1.50', new[0])
    check('some fields', [(r['LASTNAME'], cents(r, 'BALANCE')) for r in table(f['PART.DBF'])] == [(r['LASTNAME'], cents(r, 'BALANCE')) for r in new if cents(r, 'BALANCE') > 100000])
    names = [bytes(c - 32 if 97 <= c <= 122 else c for c in r['LASTNAME'][:10].encode('cp437')) for r in table(f['SORTED.DBF'])]
    check('in the order of the index', len(names) == len(old) - 1 and names == sorted(names), names)
    check('no rubbish left', not [n for n in f if n.endswith('.TMP') or n.endswith('.64X')], list(f))
for last, message in (('CREATE TABLE customer (a C(1))', 'FILE EXISTS'), ('COPY TO orders', 'FILE EXISTS'), ('ERASE customer.dbf', 'file is open'),
                      ('RENAME customer.dbf TO x.dbf', 'file is open'), ('SELECT 2\nERASE customer.dbf', 'file is open'), ('RENAME no.dbf TO x.dbf', 'NOT FOUND'),
                      ('CREATE x FROM customer', 'wrong arguments'), ('USE\nCOPY TO x', 'no table'), ('APPEND FROM orders FOR 5', 'wrong type')):
    s, f = play('refused', 'USE customer\n' + last, '{SNAP} ', disk + [('orders.dbf', orders)])
    check(last, message in s[0] and table(f['CUSTOMER.DBF']) == old and f['ORDERS.DBF'] == orders, s[0])
filler = [('fill%d' % i, bytes(40000)) for i in range(4)]
s, f = play('full', 'USE customer\nAPPEND FROM more', '{SNAP} ', disk + [('more.dbf', sample)] + filler[:3] + [('rest', bytes(8000))])
check('a full disk', 'DISK FULL' in s[0] and table(f['CUSTOMER.DBF']) == old and 'DBFSAVE.TMP' not in f, (s[0], {k: len(v) for k, v in f.items()}))

# ---- Three tables, and a file loaded beside them: the third took the room that is needed to get at the others ----
import shorten
small = shorten.first(sample, 20)
text = ''.join('SELECT %d\nUSE t%d\nINDEX ON UPPER(lastname) TO x%d\nREPLACE city WITH "place %d"\n' % (i, i, i, i) for i in (1, 2, 3))
text += 'DO part\n? t1->city, t2->city, t3->city\nWAIT\n'
part = 'PROCEDURE part\nLOCAL s\n' + ''.join('s = "text %d" + STR(%d, 5)\n' % (i, i) for i in range(45)) + '? "part ok"\nRETURN\n'
s, f = play('three', text, '{SNAP}  ', [('t%d.dbf' % i, small) for i in (1, 2, 3)], find=lambda n: part if n == 'PART' else None)
check('three tables and a file', 'part ok' in s[0] and ' '.join(s[0].split()).count('place 1 place 2 place 3') == 1, s[0])
check('all three saved', all(any(r['CITY'].strip() == 'place %d' % i for r in table(f['T%d.DBF' % i])) for i in (1, 2, 3)))

# ... and with 40 records each: when memory is short a table must do with a smaller buffer
s, f = play('three40', text, '{SNAP}  ', [('t%d.dbf' % i, sample) for i in (1, 2, 3)], find=lambda n: part if n == 'PART' else None)
check('three tables of 40 records and a file', 'part ok' in s[0], s[0])

# ... two tables with 150 or with 400 records, and a small one: an index of 150 moves to the disk when memory is short
big = open(os.path.join(ROOT, 'samples/big.dbf'), 'rb').read()
for n in 150, 400:
    part_of = shorten.first(big, n)
    text = ''.join('SELECT %d\nUSE t%d\nINDEX ON UPPER(name) TO x%d\n' % (i, i, i) for i in (1, 2, 3))
    text += """FOR i = 1 TO 3
   SELECT (i)
   FOR k = 1 TO 20
      APPEND BLANK
      REPLACE name WITH CHR(65 + k) + "-new", amount WITH i * 100 + k
   NEXT
   GO 7
   REPLACE name WITH "aaa first"
   DELETE NEXT 1
NEXT
? "found"
FOR i = 3 TO 1 STEP -1
   SELECT (i)
   SEEK "K-NEW"
   ? FOUND(), amount
   GO TOP
   ?? " ", RECNO()
   n = 0
   good = .T.
   last = ""
   DO WHILE .NOT. EOF()
      good = good .AND. LEFT(UPPER(name), 10) >= last
      last = LEFT(UPPER(name), 10)
      n = n + 1
      SKIP
   ENDDO
   ?? " ", n, good
NEXT
WAIT ""
"""
    s, f = play('three%d' % n, text, '{SNAP}  ', [('t%d.dbf' % i, part_of if i < 3 else shorten.first(big, 20)) for i in (1, 2, 3)])
    got = ' '.join(s[0].split('found')[-1].split())
    check('three indexes of %d' % n, got.startswith(' '.join('.T. %d.00 7 %d .T.' % (i * 100 + 10, 40 if i == 3 else n + 20) for i in (3, 2, 1))), s[0])
    check('and saved', all(len(table(f['T%d.DBF' % i])) == (40 if i == 3 else n + 20) and table(f['T%d.DBF' % i])[6]['deleted'] for i in (1, 2, 3)))

# ---- SET RELATION on a drive with jumps and one without: the same as SEEK for every record ----
for more in ('-1541',), ('-sd',):
    s, f = play('relation', """USE big
INDEX ON UPPER(name) TO big
SELECT 2
CREATE TABLE list (who C(20), town C(14))
APPEND FROM big FOR .F.
SELECT big
""".replace('APPEND FROM big FOR .F.\n', '') + """FOR i = 1 TO 12
   GO i * 23
   n = name
   SELECT list
   APPEND BLANK
   REPLACE who WITH IIF(i = 5, "nobody", n)
   SELECT big
NEXT
SELECT list
SET RELATION TO UPPER(who) INTO big
REPLACE ALL town WITH big->city
COUNT TO c FOR big->(RECNO()) = 0
""".replace('COUNT TO c FOR big->(RECNO()) = 0\n', ''), ' ', [('big.dbf', shorten.first(big, 300))], more=more + ('-max', '4000'))
    towns = {r['NAME'].upper(): r['CITY'] for r in reversed(table(shorten.first(big, 300)))}
    got = table(f['LIST.DBF'])
    check('relation ' + more[0], len(got) == 12 and all(r['TOWN'] == towns.get(r['WHO'].upper(), ' ' * 14) for r in got) and got[4]['TOWN'].strip() == '', [(r['WHO'], r['TOWN'], towns.get(r['WHO'].upper())) for r in got])

# ---- What Clipper programs use: a menu with messages (compiler/library), @ ... BOX, @ alone, GET M->, CLEAR GETS, F1 for Help ----
s, f = play('messages', """SET MESSAGE TO 23
SET KEY 9 TO Other
n = 2
@ 1, 5 PROMPT "First " MESSAGE "the first one"
@ 2, 5 PROMPT "(S)top " MESSAGE "leave"
@ 3, 5 PROMPT "Third"
MENU TO n
@ 5, 0 SAY n
@ 1, 5 PROMPT "First " MESSAGE "the first one"
@ 2, 5 PROMPT "Second"
SET MESSAGE TO 24 CENTER
MENU TO n
@ 6, 0 SAY n
@ 1, 5 PROMPT "A"
MENU TO n
@ 7, 0 SAY n
WAIT ""

PROCEDURE Help(prog, line, name)
@ 10, 0 SAY "This is Help"
KEYBOARD CHR(24) + CHR(13)
RETURN

PROCEDURE Other
RETURN
""", '{SNAP}{DOWN}{SNAP}{DOWN}{SNAP}s{F1}{SNAP}{STOP}{SNAP}  ', None)
l = [x.split('\n') for x in s]
check('messages', [x[23] for x in l[:3]] == ['leave', '', 'the first one'], s[2])
check('menus with them', l[3][5].strip() == '2' and l[3][6].strip() == '1' and l[3][10] == 'This is Help' and l[4][7].strip() == '0' and not l[3][23] and not l[3][24], s[4])

s, f = play('clipforms', """USE customer
city = "Sneek"
one = "ab "
two = "cd "
s = "12345678"
@ 0, 0, 24, 79 BOX s + "."
@ 2, 2, 4, 12 BOX "\u250c\u2500\u2510\u2502\u2518\u2500\u2514\u2502"
@ 6, 2, 8, 12 BOX s
@ 10, 2, 12, 12 BOX "*"
@ 14, 2 SAY "this goes away"
@ 14, 7
@ ROW(), COL() SAY "here"
SCROLL(16, 2, 17, 12, 0)
f = "W+/R , N/W, G"
SET COLOR TO &f
@ 18, 2 SAY "red "
SET COLOR TO (LEFT("R/B,,", 3))
@ 18, 10 SAY "blue"
SET COLOR TO I
@ 18, 20 SAY "turned"
SET COLOR TO
SET KEY 5 TO Ready
@ 20, 2 GET M->city
@ 21, 2 GET one
@ 22, 2 GET two
READ
@ 20, 40 SAY M->city + city
@ 21, 40 SAY one + two + STR(LASTKEY(), 3)
@ 22, 2 GET two
CLEAR GETS
READ
@ 22, 40 SAY "no form"
WAIT ""

PROCEDURE Ready
CLEAR GETS
RETURN
""", '{SNAP}Joure{RET}x{UP}{SNAP}  ', disk)
l = s[0].split('\n')
check('box with signs in a variable', l[0] == '1' + '2' * 78 + '3' and l[1] == '8' + '.' * 78 + '4' and l[24] == '7' + '6' * 78, s[0])
check('three boxes', [x[2:13] for x in l[2:5] + l[6:9] + l[10:13]] == ['\u250c' + '\u2500' * 9 + '\u2510', '|.........|', '\u2514' + '\u2500' * 9 + '\u2518',
      '12222222223', '8.........4', '76666666665', '***********', '*.........*', '***********'], s[0])
check('@ alone', l[14] == '8.this here', s[0])
check('SCROLL', l[16] == '8.' + ' ' * 11 + '.' * 66 + '4', s[0])
m = open(os.path.join(run.OUT, 'clipforms.1'), 'rb').read()
check('SET COLOR TO &f', [m[0xcc00 + 18 * 40 + c] for c in (1, 5, 10)] == [0x12, 0x26, 0x0f], [hex(m[0xcc00 + 18 * 40 + c]) for c in (1, 5, 10)])
l = s[1].split('\n')
check('GET M->', l[20][40:].startswith('JoureAuckland'), s[1])
check('CLEAR GETS', l[21][40:49] == 'xb cd   5' and l[22][40:47] == 'no form', s[1])
check('the field is the same', table(f['CUSTOMER.DBF']) == old)

# ---- SAVE SCREEN and what belongs to it: the picture and the colours must be the same again, bit for bit ----
s, f = play('windows', """LOCAL whole
SET COLOR TO W+/B
CLEAR
FOR i = 0 TO 23
   @ i, i SAY CHR(65 + i) + " some words \u00e9\u00df\u2592\u2588 {}~"
NEXT
@ 24, 64 SAY "the last corner!"
SET COLOR TO GR+/R
@ 5, 10 SAY "yellow on red"
SET COLOR TO W+/B
@ 7, 11 TO 7, 20 INVERT
WAIT ""
SAVE SCREEN
FOR n = 1 TO 3
   DO Popup WITH n
NEXT
WAIT ""
CLEAR
RESTORE SCREEN
SAVE SCREEN TO whole
CLEAR
WAIT ""
RESTORE SCREEN FROM whole
WAIT ""
SCROLL(2, 10, 8, 40, 2)
SCROLL(12, 11, 18, 41, -1)
SCROLL(20, 10, 21, 50, 9)
WAIT ""

PROCEDURE Popup(n)
LOCAL old, i
FOR i = 1 TO 5
   old = SAVESCREEN(n, 7, n + 6, 40 - n)
   SET COLOR TO N/W
   @ n, 7 CLEAR TO n + 6, 40 - n
   SET COLOR TO W+/B
   RESTSCREEN(n, 7, n + 6, 40 - n, old)
NEXT
RETURN
""", '{SNAP} {SNAP} {SNAP} {SNAP} {SNAP}  ', None)
m = [open(os.path.join(run.OUT, 'windows.%d' % i), 'rb').read() for i in range(1, 6)]
seen = [x[0xe000:0xff40] + x[0xcc00:0xcfe8] for x in m]
check('SAVESCREEN and RESTSCREEN', seen[1] == seen[0] and seen[2] != seen[0], s[1])
check('SAVE SCREEN and RESTORE SCREEN', seen[3] == seen[0], s[3])
a, b = [x.split('\n') for x in (s[3], s[4])]
a, b = [[l.ljust(80) for l in x] for x in (a, b)]
check('SCROLL up', all(b[y][10:41] == a[y + 2][10:41] for y in range(2, 7)) and not b[7][10:41].strip() and not b[8][10:41].strip() and all(b[y][:10] + b[y][41:] == a[y][:10] + a[y][41:] for y in range(2, 9)), s[4])
check('SCROLL down', all(b[y][11:42] == a[y - 1][11:42] for y in range(13, 19)) and not b[12][11:42].strip(), s[4])
check('SCROLL away', not b[20][10:51].strip() and not b[21][10:51].strip() and b[22] == a[22], s[4])
s, f = play('nextkey', """t = SECONDS()
DO WHILE SECONDS() - t < 1
ENDDO
@ 0, 0 SAY NEXTKEY()
@ 1, 0 SAY NEXTKEY()
@ 2, 0 SAY INKEY()
@ 3, 0 SAY NEXTKEY()
@ 4, 0 SAY INKEY() + INKEY()
@ 5, 0 SAY NEXTKEY()
KEYBOARD CHR(13)
WAIT ""
""", 'xy{UP}', disk, end='waits for a key', more=('-buffer',))
m = open(os.path.join(run.OUT, 'nextkey.mem'), 'rb').read()
check('NEXTKEY', [l.strip() for l in screen.text(m).split('\n')[:6]] == ['120', '120', '120', '121', '126', '0'], screen.text(m))

# ---- ACCEPT changes the variable, not the field with its name ----
s, f = play('accept', """USE customer
ACCEPT "Town: " TO city
@ 5, 0 SAY city + M->city
WAIT ""
""", 'Sneek{RET}{SNAP}  ', disk)
check('ACCEPT and a field', s[0].split('\n')[5] == 'Auckland      Sneek' and table(f['CUSTOMER.DBF']) == old, s[0])

# ---- DBEDIT(): the append mode. New records with and without an index, in an empty table, and none after all ----
editing = """
adding = .F.
DBEDIT(3, 2, 10, 60, "", "Edit")
@ 20, 0 SAY RECNO()
CLOSE DATABASES

FUNCTION Edit(mode, col)
LOCAL f := FIELD(col), v
DO CASE
CASE mode = 1 .AND. adding
   adding = .F.
   RETURN IIF(EOF(), 3, 2)
CASE mode > 1 .AND. mode < 4 .AND. LASTKEY() = 24 .AND. .NOT. (adding .AND. EOF())
   adding = .T.
   RETURN 3
CASE mode = 4 .AND. LASTKEY() = 27
   RETURN 0
CASE mode = 4 .AND. LASTKEY() = 13
   v = &f
   @ ROW(), COL() GET v
   READ
   IF LASTKEY() <> 27
      IF EOF()
         APPEND BLANK
      ENDIF
      REPLACE &f WITH v
   ENDIF
ENDCASE
RETURN 1
"""
two = '{RET}7{RET}{RIGHT}{RET}New one{RET}{DOWN}{RET}8{RET}'
for name, begin in ('append', 'USE orders'), ('appendidx', 'USE orders\nINDEX ON number TO nr'):
    s, f = play(name, begin + '\nGO BOTTOM' + editing, '{SNAP}{DOWN}{SNAP}' + two + '{SNAP}{DOWN}{SNAP}{RET}5{STOP}{UP}{SNAP}{STOP} ', disk + [('orders.dbf', orders)], end='waits for a key', more=('-buffer',))
    got = table(f['ORDERS.DBF'])
    check(name + ': two new records', got[:-2] == table(orders) and [r['NUMBER'].strip() for r in got[-2:]] == ['7', ''] and got[-2]['NAME'].strip() == 'New one', got[-2:])
    l = s[1].split('\n')
    check(name + ': an empty line', '2024' in l[9] and l[10].strip(' \u2588|') == '', s[1])
    l = s[4].split('\n')
    check(name + ': back in the list', all(x.strip(' \u2588|') for x in l[5:11]), s[4])
s, f = play('appendnew', 'CREATE TABLE new (n N(5), code C(9))' + editing, '{SNAP}{DOWN}{SNAP}' + two + '{UP}{SNAP}{STOP} ', disk, end='waits for a key', more=('-buffer',))
check('append in an empty table', [(r['N'].strip(), r['CODE'].strip()) for r in table(f['NEW.DBF'])] == [('7', 'New one'), ('', '8')], table(f['NEW.DBF']))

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

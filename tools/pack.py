#!/usr/bin/env python3
"""pack.py DIR NAME - after Oscar64: puts KETCH.OPEN into the slot of the runtime, so that a program is one
file to load. DIR/NAME.prg and DIR/ketchopen.prg -> DIR/NAME.prg. (The other parts stay files.)"""
import os, re, sys
d, name = sys.argv[1:3]
src = open(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'runtime/ketch.cpp')).read()
start, end = (int(re.search(r'#define SLOT_%s\s+(0x\w+)' % x, src)[1], 16) for x in ('START', 'END'))
main = open(os.path.join(d, name + '.prg'), 'rb').read()
part = open(os.path.join(d, 'ketchopen.prg'), 'rb').read()
at = int.from_bytes(main[:2], 'little')
assert int.from_bytes(part[:2], 'little') == start
main = main.ljust(start - at + 2, b'\0') + part[2:]
open(os.path.join(d, name + '.prg'), 'wb').write(main.ljust(end - at + 2, b'\0'))
free = lambda n, p: print('%-11s %5d bytes, %4d free' % (n, len(p) - 2, end - start - len(p) + 2))
for n in 'open', 'index', 'save', 'big', 'merge', 'print', 'files', 'copy', 'game', 'extra', 'text':
    free('KETCH.' + n.upper(), open(os.path.join(d, 'ketch%s.prg' % n), 'rb').read())

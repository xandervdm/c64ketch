#!/usr/bin/env python3
"""speed.py FILE.prg - run a program in Oscar64's emulator and count its p-code instructions.

The simulator has no video chip: a real C64 is some 6% slower."""
import os, re, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [os.path.join(ROOT, 'tests'), os.path.join(ROOT, 'compiler')]
import ketch, run
p = ketch.Compiler(open(sys.argv[1], encoding='utf-8').read()).compile()
text, end = run.run_pcode('speed', p, '-dTEXT_ONLY')
print(text)
secs = sum(float(x) for x in re.findall(r'(\d+\.\d\d)$', text, re.M))
text, raw = run.run_pcode('speed', p, '-dTEXT_ONLY', '-dCOUNT')
n = int(re.search(r'COUNT (\d+)', text)[1])
print('%d,000 instructions, about %d a second' % (n, n * 1000 / secs))

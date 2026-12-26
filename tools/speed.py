#!/usr/bin/env python3
"""speed.py FILE.prg - run a program that measures itself with SECONDS() in Oscar64's emulator.

The simulator has no video chip: a real C64 is some 6% slower."""
import os, re, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [os.path.join(ROOT, 'tests'), os.path.join(ROOT, 'compiler')]
import ketch, run
p = ketch.Compiler(open(sys.argv[1], encoding='utf-8').read()).compile()
text, end = run.run_pcode('speed', p, '-dTEXT_ONLY')
print(text)

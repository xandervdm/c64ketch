#!/usr/bin/env python3
"""checkcalls.py - who calls code in the slot (KETCH.OPEN, KETCH.SAVE, KETCH.BIG)? From build/ketch-rt.asm.

Only the functions in ALLOWED may: they call use_part() first (new_text() has give_back() in it). And code in the slot must never call
something that loads the other part over it. Both would crash, but only while the program runs."""
import os, re, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ALLOWED = {'main', 'new_text', 'reopen', 'pack', 'build_index', 'commit', 'grow_index', 'do_use', 'do_index', 'reindex', 'append_blank', 'give_back', 'run'}
LOADERS = {'load_part', 'use_part', 'reopen', 'pack', 'visible', 'seek', 'build_index', 'commit', 'grow_index', 'do_use', 'do_index', 'reindex', 'append_blank', 'may_change', 'replace', 'close_table',
           'close_index', 'go_end', 'index_ready', 'run', 'vm_call', 'give_back', 'new_text', 'field_value'}
src = open(os.path.join(ROOT, 'runtime/ketch.cpp')).read()
start, end = (int(re.search(r'#define SLOT_%s\s+(0x\w+)' % x, src)[1], 16) for x in ('START', 'END'))
bad, name, n = 0, '', 0
for l in open(os.path.join(ROOT, 'build/ketch-rt.asm'), errors='replace'):
    m = re.match(r'(\S+): ; ', l)
    if m:
        name = m[1]
    m = re.match(r'(?:\w+:)?([0-9a-f]{4}) : \w\w \w\w \w\w (?:JSR|JMP) \$([0-9a-f]{4}) ; \((.*?)(?:\.\w+)? \+', l)
    if not m:
        continue
    at, to, what = int(m[1], 16), int(m[2], 16), m[3].split('(')[0]
    inside = lambda a: start <= a < end
    n += 1
    # ($outline: a piece that several of the allowed ones share; only build_small() is called that way)
    if name.startswith('$outline') and what == 'build_small':
        continue
    if inside(to) and not inside(at) and name.split('@')[0] not in ALLOWED:
        bad += 1
        print('%s calls %s in the slot' % (name, what))
    if inside(at) and not inside(to) and what.split('@')[0] in LOADERS:
        bad += 1
        print('%s, in the slot, calls %s' % (name, what))
print('%d calls, %d bad calls' % (n, bad))
sys.exit(bad != 0)

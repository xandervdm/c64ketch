#!/usr/bin/env python3
"""sizes.py [N] - what takes the memory in the runtime (from build/ketch-rt.map), and the N biggest functions"""
import os, re, sys, collections
f = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'build', 'ketch-rt.map')
part, items = collections.Counter(), []
for l in open(f, errors='replace'):
    m = re.match(r'\s*(?:\S+:)?([0-9a-f]{4,6}) - ([0-9a-f]{4,6})\s*:\s*(.+),\s*(\S+)\s*$', l, re.I)
    if not m or ':' not in m[4]:
        continue
    n, name, sec = int(m[2], 16) - int(m[1], 16), m[3], m[4].split(':')[1]
    if sec in ('bss', 'low', 'work', 'cells'):
        part['memory: ' + sec] += n
    elif 'Dbf' in name:
        part['program: tables library'] += n
    elif 'Soft80' in name or 'Console' in name:
        part['program: 80 column library'] += n
    else:
        part['program: Ketch, and Oscar64\'s own'] += n
        items.append((n, name))
for k, v in sorted(part.items()):
    print('%6d  %s' % (v, k))
for n, name in sorted(items, reverse=True)[:int(sys.argv[1]) if len(sys.argv) > 1 else 0]:
    print('%6d    %s' % (n, name))

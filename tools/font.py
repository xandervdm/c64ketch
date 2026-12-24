#!/usr/bin/env python3
"""font.py OUT - the font of lib/soft80 as 1024 bytes, which ketch.py puts into every program"""
import os, re, sys
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
s = open(os.path.join(root, 'lib/soft80/soft80_font.h')).read()
data = bytes(int(x, 16) for x in re.findall(r'0x([0-9A-F]{2})', s[s.index('= {'):]))
assert len(data) == 1024
open(sys.argv[1], 'wb').write(data)

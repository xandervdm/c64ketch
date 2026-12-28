#!/usr/bin/env python3
"""checkcalls.py - who calls code in the slot (KETCH.OPEN, KETCH.SAVE ...)? From build/ketch-rt.asm.

Only the functions in ALLOWED may: they call use_part() first (new_text() has give_back() in it). And code in the slot must never call
something that loads the other part over it, or a function of another part. All would crash, but only while the program runs.

The same for the code at $D000 (ketchram): only what switches the I/O chips off may call it, and it must not call anything
that needs them or the KERNAL."""
import os, re, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ALLOWED = {'report', 'files', 'index_room', 'print_part', 'function', 'main', 'new_text', 'reopen', 'pack', 'build_index', 'commit', 'grow_index', 'do_use', 'do_index', 'reindex', 'append_blank', 'give_back', 'less_memory', 'do_USE', 'keep_record', 'do_FUNC'}
LOADERS = {'report', 'files', 'index_room', 'sync', 'print_part', 'to_printer', 'put_out', 'out_text', 'show', 'keep_record', 'go_record', 'go_place', 'select_area', 'all_areas', 'make_room', 'load_part', 'use_part', 'reopen', 'pack', 'visible', 'seek', 'build_index', 'commit', 'grow_index', 'do_use', 'do_index', 'reindex', 'append_blank', 'may_change', 'replace', 'close_table',
           'close_index', 'go_end', 'index_ready', 'run', 'vm_call', 'give_back', 'new_text', 'field_value'}
RAM = {'add_sub', 'Dbf::Table::convert', 'date_sum', 'days_between', 'small_function', 'collect', 'shift', 'evict_one', 'make_room', 'to_bottom', 'copy_state', 'parse_picture', 'Dbf::parse_date', 'function', 'transform', 'add_get', 'get_line', 'read_gets'}
RAM_USES = {'size_of', 'start_of', 'get', 'load32', 'set', '__mul32', '__divmod32', '__divmod', '__mul16', 'Dbf::put2', 'cell_lives', 'text_of', 'loaded_at', 'set_address', 'memmove', 'memcpy', '__mul16', '__mul16by8', 'Dbf::Table::buffer_moved', 'Dbf::Index::storage_moved'}
src = open(os.path.join(ROOT, 'runtime/ketch.cpp')).read()
start, end = (int(re.search(r'#define SLOT_%s\s+(0x\w+)' % x, src)[1], 16) for x in ('START', 'END'))
lines = open(os.path.join(ROOT, 'build/ketch-rt.asm'), errors='replace').read().split('\n')
home = {}                       # the parts a function is in
for l in lines:
    m = re.match(r'(\S+): ; |(\w+):([0-9a-f]{4}) : ', l)
    if m and m[1]:
        name = m[1].split('@')[0]
    elif m and start <= int(m[3], 16) < end:
        home.setdefault(name, set()).add(m[2])
starts = set()                  # where the functions of each part begin
for l in lines:
    m = re.match(r'(\S+): ; ', l)
    if m:
        name = m[1]
    m = re.match(r'(\w+):([0-9a-f]{4}) : ', l)
    if m and name:
        starts.add((m[1], int(m[2], 16)))
        name = ''
bad, name, n = 0, '', 0
for l in lines:
    m = re.match(r'(\S+): ; ', l)
    if m:
        name = m[1]
    m = re.match(r'(?:\w+:)?([0-9a-f]{4}) : \w\w \w\w \w\w (?:JSR|JMP) \$([0-9a-f]{4}) ; \((.*?)(?:\.\w+)? \+', l)
    if not m:
        continue
    at, to, what = int(m[1], 16), int(m[2], 16), m[3].split('(')[0]
    inside = lambda a: start <= a < end
    if l.startswith('ketchghost'):          # (not in the program)
        continue
    n += 1
    under = lambda a: 0xd000 <= a < 0xdc00
    if under(to) and not under(at) and name.split('@')[0] not in RAM:
        bad += 1
        print('%s calls %s, under the I/O chips' % (name, what))
    if under(at) and not under(to) and what.split('@')[0] not in RAM_USES:
        bad += 1
        print('%s, under the I/O chips, calls %s' % (name, what))
    # ($outline: a piece that several of the allowed ones share; only build_small() is called that way)
    if name.startswith('$outline') and what == 'build_small':
        continue
    if inside(to) and not inside(at) and name.split('@')[0] not in ALLOWED:
        bad += 1
        print('%s calls %s in the slot' % (name, what))
    if inside(at) and inside(to) and l.split(':')[0] not in home.get(what.split('@')[0], ()):
        bad += 1
        print('%s calls %s of another part' % (name, what))
    # (the listing names what is at that address in some part, so look at the address itself)
    elif inside(at) and inside(to) and 'JSR' in l and (l.split(':')[0], to) not in starts:
        bad += 1
        print('%s calls $%04x (%s): nothing begins there in its own part' % (name, to, what))
    if inside(at) and not inside(to) and what.split('@')[0] in LOADERS:
        bad += 1
        print('%s, in the slot, calls %s' % (name, what))
# Is the zero page of the calculations (ketch.cpp) still free? Oscar64's own variables have a name with a capital there.
# (Building a big index never calculates)
name = ''
for l in lines:
    m = re.match(r'(\S+): ; ', l)
    if m:
        name = m[1]
    m = re.match(r'(?:\w+:)?[0-9a-f]{4} : [0-9a-f]{2} (7[6-9a-f]|8[0-9a-f]) __ \w{3} \(?[TS]\d+\b', l)
    if m and name != 'Dbf::Index::build_big':
        bad += 1
        print('%s uses $%s, where the calculations are' % (name, m[1]))
# Does every branch go to the begin of an instruction? Oscar64 f7bd3d5 once made a loop that jumped one byte too far back
begins, branches, name = set(), [], ''
for l in lines:
    m = re.match(r'(\S+): ; ', l)
    if m:
        name = m[1]
    m = re.match(r'(\w+|--):([0-9a-f]{4}) : \w\w (\w\w|__) \S\S (\w{3})', l)
    if m:
        begins.add((m[1], int(m[2], 16)))
        if m[4] in ('BNE', 'BEQ', 'BCC', 'BCS', 'BMI', 'BPL', 'BVC', 'BVS'):
            d = int(m[3], 16)
            branches.append((name, m[1], int(m[2], 16) + 2 + (d - 256 if d > 127 else d)))
for name, part, to in branches:
    if (part, to) not in begins:
        bad += 1
        print('%s jumps to $%04x, where no instruction begins' % (name, to))
if len(branches) < 1000:
    bad += 1
    print('no branches found: does the listing look different?')
print('%d calls, %d branches, %d bad' % (n, len(branches), bad))
sys.exit(bad != 0)

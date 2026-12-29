#!/usr/bin/env python3
"""run.py - test the compiler and the runtime.

    python3 tests/run.py [name ...]     -v shows what a program printed, -n runs without checking
                                        -w writes the .out files: only after reading them!

tests/prg/NAME.prg is compiled with ketch.py and run by the real runtime in a small C64 simulator
(tests/c64). What it prints must be NAME.out, which is checked by hand. A file with "* ERROR: text"
in its first line must be refused by the compiler with that message. The first lines can also have
"* DISK: name=file ..." for a disk in the drive; file.dbf:20 takes its first 20 records.
"""
import concurrent.futures, glob, os, re, shutil, subprocess, sys, threading

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'build', 'test')
C64 = os.path.join(OUT, 'c64')
lock = threading.Lock()
sys.path[:0] = [os.path.join(ROOT, 'compiler'), os.path.join(ROOT, 'tools')]
import ketch
import disk as disks
import shorten


def find_oscar():
    for p in (os.environ.get('OSCAR64'), os.path.join(ROOT, '../tools/oscar64/bin/oscar64'), shutil.which('oscar64')):
        if p and os.path.exists(p):
            return os.path.abspath(p)
    sys.exit('Oscar64 not found: put it in the PATH or in $OSCAR64')


def ascii(data):
    """What the C64 printed (PETSCII) as normal text"""
    return ''.join(chr(c + 32) if 65 <= c <= 90 else chr(c - 128) if 193 <= c <= 218 else '\n' if c == 13 else chr(c)
                   for c in data if c not in (14, 142, 147))


ready = {}
def build(*options):
    """The simulator, and the runtime with these options, both made once; returns the runtime"""
    with lock:
        os.makedirs(OUT, exist_ok=True)
        if 'c64' not in ready:
            subprocess.run(['c++', '-O2', '-std=c++11', '-o', C64, os.path.join(ROOT, 'tests/c64/c64.cpp')], check=True)
            subprocess.run([sys.executable, os.path.join(ROOT, 'tools/font.py'), os.path.join(OUT, 'ketch-font.bin')], check=True)
            ready['c64'] = True
        if options not in ready:
            d = os.path.join(OUT, 'rt' + ''.join(options))
            os.makedirs(d, exist_ok=True)
            shutil.copy(os.path.join(OUT, 'ketch-font.bin'), d)
            f = os.path.join(d, 'ketch-rt.prg')
            r = subprocess.run([find_oscar(), '-n', '-O2', '-Oo', '-tf=prg', '-i=lib', '-i=runtime', *options, '-o=' + f, 'runtime/ketch.cpp'],
                               capture_output=True, cwd=ROOT)
            if r.returncode:
                sys.exit((r.stdout + r.stderr).decode('latin1')[-3000:])
            subprocess.run([sys.executable, os.path.join(ROOT, 'tools/pack.py'), d, 'ketch-rt'], check=True, capture_output=True)
            ready[options] = f
        return ready[options]


def run_pcode(name, pcode, *options, keys=' ', disk=None, more=(), parts=(), game=True, extra=True, text=True):
    """Run p-code in the simulator; returns (what it printed, how it ended). The memory at the end is
    in build/test/NAME.mem, the disk in NAME.d64."""
    runtime = build(*options)
    f = os.path.join(OUT, name)
    open(f + '.prg', 'wb').write(ketch.join_runtime(pcode, runtime)[0])
    image = '-'
    if disk or parts:
        image = f + '.in.d64'
        d = os.path.dirname(runtime)
        ketch_parts = [('ketch.' + p, open(os.path.join(d, 'ketch%s.prg' % p), 'rb').read()) for p in ('open', 'index', 'save', 'big', 'merge', 'print', 'files', 'copy') + (('game',) if game else ()) + (('extra',) if extra else ()) + (('text',) if text else ())]
        open(image, 'wb').write(disks.image(list(disk or []) + list(parts) + ketch_parts))
    r = subprocess.run([C64, f + '.prg', image, keys, f, *more], capture_output=True)
    text, _, end = r.stdout.rpartition(b'\nEND ')
    return ascii(text), end.decode('latin1')


def disk_files(source):
    m = re.search(r'^\* DISK: (.*)', source, re.M)
    out = []
    for a in m[1].split() if m else []:
        name, file = a.split('=')
        file, _, n = file.partition(':')
        data = open(os.path.join(ROOT, file), 'rb').read()
        out.append((name, shorten.first(data, int(n)) if n else data))
    return out


def test(name):
    path = os.path.join(ROOT, 'tests', 'prg', name + '.prg')
    source = ketch.load_source(path)
    want_error = re.match(r'\* ERROR: (.*)', source)
    try:
        c = ketch.Compiler(source, ketch.finder(path))
        pcode = c.compile()
    except ketch.Error as e:
        return bool(want_error) and want_error[1] in str(e), str(e)
    if want_error:
        return False, 'compiled, but should give: ' + want_error[1]
    text, end = run_pcode(name, pcode, '-dTEXT_ONLY', disk=disk_files(source), parts=c.parts)
    if not end.startswith('back to BASIC'):
        return False, text + end
    text = text.replace('\nPress a key', '')
    text = '\n'.join(l.rstrip() for l in text.strip('\n').split('\n')) + '\n'
    want = path[:-4] + '.out'
    if name == 'flow':
        # Again, but every function is called from C++, as VALID will do: run() inside run()
        c = ketch.Compiler(source)
        p = bytearray(c.compile())
        for at, op, _ in c.listing:
            if op == 'CALL':
                p[at] = 44
        again, end = run_pcode('flow2', bytes(p), '-dTEXT_ONLY')
        if again.replace('Press a key', '').split() != text.split():
            return False, 'run() inside run(): ' + again + end
    if '-n' in sys.argv:
        return True, text
    if '-w' in sys.argv:
        open(want, 'w', encoding='utf-8').write(text)
    return os.path.exists(want) and open(want, encoding='utf-8').read() == text, text


def main():
    names = [a for a in sys.argv[1:] if a[0] != '-']
    names = names or sorted(os.path.basename(f)[:-4] for f in glob.glob(os.path.join(ROOT, 'tests/prg/*.prg'))
                            if not os.path.basename(f).startswith('part_'))    # (part_...: called by another one)
    bad = 0
    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as ex:
        for name, (ok, text) in zip(names, ex.map(test, names)):
            print('ok  ' if ok else 'FAIL', name)
            bad += not ok
            if not ok or '-v' in sys.argv or '-n' in sys.argv:
                print(re.sub('^', '     ', text, flags=re.M))
    print('all %d passed' % len(names) if not bad else '%d of %d FAILED' % (bad, len(names)))
    return bad != 0


if __name__ == '__main__':
    sys.exit(main())

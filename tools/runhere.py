#!/usr/bin/env python3
"""runhere.py PROGRAM.prg         compile it, put it on a disk with all tables in its folder, and start it in VICE
runhere.py -back PROGRAM.prg   copy the tables from its disk in build/ to its folder: what was typed in VICE

For the tasks of VS Code (.vscode/tasks.json); see docs/DEVELOPING.md. The old table is kept as NAME.dbf.old."""
import os, subprocess, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tests'))


def main():
    back = '-back' in sys.argv
    source = [a for a in sys.argv[1:] if a[0] != '-']
    if len(source) != 1 or not source[0].lower().endswith('.prg'):
        sys.exit(__doc__)
    folder, name = os.path.split(os.path.abspath(source[0]))
    tables = [f for f in sorted(os.listdir(folder)) if f.lower().endswith('.dbf')]
    if not back:
        sys.exit(subprocess.run([sys.executable, os.path.join(ROOT, 'compiler', 'ketch.py'), source[0], '-r']
                                + [os.path.join(folder, t) for t in tables]).returncode)
    from session_tools import files
    image = os.path.join(ROOT, 'build', os.path.splitext(name)[0] + '.d64')
    if not os.path.exists(image):
        sys.exit('there is no disk ' + os.path.relpath(image))
    for n, data in files(image).items():
        if not n.upper().endswith('.DBF'):
            continue
        # (the name as it is in the folder, whatever the capitals)
        to = os.path.join(folder, next((t for t in tables if t.upper() == n.upper()), n.lower()))
        if os.path.exists(to):
            if open(to, 'rb').read() == data:
                continue
            os.replace(to, to + '.old')
        open(to, 'wb').write(data)
        print('%s: %d bytes' % (os.path.relpath(to), len(data)))


if __name__ == '__main__':
    main()

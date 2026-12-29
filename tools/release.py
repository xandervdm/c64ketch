#!/usr/bin/env python3
"""release.py - ./build.sh release: packs build/c64ketch-VERSION.zip, for people who have only Python and VICE.

It takes the files that git knows, builds them in an empty folder, and packs them with the runtime and the disks. So nothing
of the author's own gets in: no tables that were filled in while testing, and no files that were forgotten in git."""
import os, re, shutil, subprocess, sys, tempfile, zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RUNTIME = ['ketch-rt.prg', 'ketch-font.bin', 'ketchram.prg'] + ['ketch%s.prg' % p for p in ('open', 'index', 'save', 'big', 'merge', 'print', 'files', 'copy', 'game', 'extra', 'text')]
DISKS = ['ketch', 'orders', 'games', 'menu', 'dbu', 'shop', 'trader', 'letters', 'cargo', 'big']
git = lambda *a: subprocess.run(['git', '--no-optional-locks', '-C', ROOT, *a], check=True, capture_output=True, text=True).stdout


def main():
    version = re.search(r"^RELEASE = '(.*?)'", open(os.path.join(ROOT, 'compiler/ketch.py'), encoding='utf-8').read(), re.M)[1]
    changed = git('status', '--short').strip()
    if changed:
        sys.exit('Commit these first, so that the zip is the same as what is on GitHub:\n' + changed)
    names = [n for n in git('ls-files', '-z').split('\0') if n and os.path.exists(os.path.join(ROOT, n))]
    top = 'c64ketch-' + version
    with tempfile.TemporaryDirectory() as temp:
        new = os.path.join(temp, top)
        for n in names:
            os.makedirs(os.path.dirname(os.path.join(new, n)), exist_ok=True)
            shutil.copy2(os.path.join(ROOT, n), os.path.join(new, n))
        print('building it in an empty folder ...')
        r = subprocess.run(['sh', './build.sh'], cwd=new, capture_output=True, text=True)
        if r.returncode:
            sys.exit((r.stdout + r.stderr)[-2000:])
        # The compiler of the zip must work as it is
        subprocess.run([sys.executable, 'compiler/ketch.py', 'samples/hello.prg', '-o', os.path.join(temp, 'x.prg')], cwd=new, check=True, capture_output=True)
        out = os.path.join(ROOT, 'build', top + '.zip')
        os.makedirs(os.path.dirname(out), exist_ok=True)
        with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
            def add(path, name):
                i = zipfile.ZipInfo.from_file(path, top + '/' + name)
                i.compress_type = zipfile.ZIP_DEFLATED
                with open(path, 'rb') as f:
                    z.writestr(i, f.read())
            add(os.path.join(new, 'docs/START.txt'), 'START.txt')
            for n in names:
                if n != 'docs/START.txt' and n != 'CLAUDE.md':
                    add(os.path.join(new, n), n)
            for n in RUNTIME:
                add(os.path.join(new, 'build', n), 'build/' + n)
            for n in DISKS:
                add(os.path.join(new, 'build', n + '.d64'), 'disks/%s.d64' % n)
        print('built %s: %d files, %d KB' % (os.path.relpath(out, ROOT), len(zipfile.ZipFile(out).namelist()), os.path.getsize(out) // 1024))


if __name__ == '__main__':
    main()

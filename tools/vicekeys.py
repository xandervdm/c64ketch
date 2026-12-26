#!/usr/bin/env python3
"""vicekeys.py PATH/x64sc - the options that let + and - of the numeric keypad work in VICE.

VICE gives the keypad to an extra keypad in the joystick port, so the C64 never sees it. This copies VICE's own symbolic
keymap to build/vice.vkm with those two keys changed, and prints the options to use it. It prints nothing if there is no
such keymap: then VICE starts as always. VICE itself isn't changed."""
import os, re, shutil, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KEYS = {'KP_Add': '5 0 8', 'KP_Subtract': '5 3 8'}      # row and column on the C64; 8: with SHIFT or without


def options(vice):
    top = os.path.dirname(os.path.dirname(os.path.realpath(shutil.which(vice) or vice)))
    for place in ('VICE.app/Contents/Resources/share/vice', 'share/vice', 'share/games/vice'):
        source = os.path.join(top, place, 'C64', 'gtk3_sym.vkm')
        if os.path.exists(source):
            break
    else:
        return []
    text = open(source, encoding='latin1').read()
    text = re.sub(r'(?m)^(%s)[ \t].*\n' % '|'.join(KEYS), '', text).rstrip('\n')
    text += '\n\n# C64 Ketch: + and - of the numeric keypad\n' + ''.join('%s %s\n' % k for k in KEYS.items())
    out = os.path.join(ROOT, 'build', 'vice.vkm')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, 'w', encoding='latin1').write(text)
    return ['-keymap', '2', '-symkeymap', out]


if __name__ == '__main__':
    print('\n'.join(options(sys.argv[1])))

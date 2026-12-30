#!/usr/bin/env python3
"""ketch.py - the C64 Ketch compiler: a .prg of Summer '87 style source becomes a C64 program.

    python3 compiler/ketch.py hello.prg             writes build/hello.c64.prg
    python3 compiler/ketch.py hello.prg -o NAME     another name
        -p    write only the p-code
        -l    also list the p-code
        -d    also make a disk: python3 compiler/ketch.py my.prg -d customer.dbf ... makes build/my.d64
        -r    make that disk, and start the program in VICE
              Other programs can go along, for RUN: menu.prg -d guess.prg look.prg customer.dbf
        -u    don't pack the program: it is a third bigger, but starts 4 seconds sooner from a very fast drive
        -w    warn when a procedure changes a variable that it has not declared

HOW IT WORKS. Lexer cuts a line into tokens. Compiler goes through the statements once, from top
to bottom, and writes p-code at the same time (docs/PCODE.md); jumps forward are filled in later.
It keeps no tree of the program, so that a compiler on the C64 itself could work the same way.
docs/LANGUAGE.md tells what it understands.
"""
import os, re, sys, zlib
import squeeze

RELEASE = '0.11.1'      # of Ketch as a whole; the names of the zip and docs come from it
VERSION = 20            # of the p-code
MAX_FILES = 100         # as in runtime/ketch.cpp
TEXT_END = 0xbd00       # as in runtime/ketch.cpp
PCODE_AT = 0xa2d0       # SLOT_END there: where the p-code of a program is
POOL = 160              # bytes for conditions that are translated on the C64: see add_pool()
POOL_CODE = '''FUNCTION __Value(s)
IF TYPE(s) == "U"
   _Eval(s)
   RETURN _RUN()
ENDIF
RETURN &s
FUNCTION __Type(s)
IF TYPE(s) == "U"
   RETURN _Eval(s, 2)
ENDIF
RETURN TYPE(s)
'''
LOAD_END = 0xc400       # what is loaded can go further: the variables there are only used after the start
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# name: least and most arguments. The order is that of the F_ list in runtime/ketch.cpp.
FUNCTIONS = {
    'SUBSTR': (2, 3), 'UPPER': (1, 1), 'LOWER': (1, 1), 'TRIM': (1, 1), 'LTRIM': (1, 1), 'ASC': (1, 1), 'VAL': (1, 1),
    'AT': (2, 2), 'RAT': (2, 2), 'REPLICATE': (2, 2), 'CTOD': (1, 1), 'STR': (1, 3), 'INT': (1, 1), 'ABS': (1, 1),
    'DTOC': (1, 1), 'DTOS': (1, 1), 'LEN': (1, 1), 'SPACE': (1, 1), 'CHR': (1, 1), 'SECONDS': (0, 0), 'PCOUNT': (0, 0),
    'EOF': (0, 0), 'BOF': (0, 0), 'RECNO': (0, 0), 'LASTREC': (0, 0), 'DELETED': (0, 0), 'INKEY': (0, 1), 'LASTKEY': (0, 0),
    'EMPTY': (1, 1), 'ROW': (0, 0), 'COL': (0, 0), 'FOUND': (0, 0), 'TRANSFORM': (2, 2), '(RANGE)': (3, 3),
    'SELECT': (0, 0), 'YEAR': (1, 1), 'MONTH': (1, 1), 'DAY': (1, 1), 'DOW': (1, 1), 'MAX': (2, 2), 'MIN': (2, 2),
    'ROUND': (2, 2), 'FILE': (1, 1), 'PROW': (0, 0), 'PCOL': (0, 0), 'SETPRC': (2, 2), 'ISPRINTER': (0, 0), 'AFILL': (2, 4),
    'ASCAN': (2, 4), 'ASORT': (1, 3), 'ACOPY': (2, 5), 'ADEL': (2, 2), 'AINS': (2, 2), 'FCOUNT': (0, 0), 'FIELD': (1, 1),
    'TYPE': (1, 1), 'UPDATED': (0, 0), 'READVAR': (0, 0), 'RANDOM': (1, 1), 'ADIR': (1, 2), 'VALTYPE': (1, 1),
    'FIELDSIZE': (1, 1), 'FIELDDECI': (1, 1), 'DATE': (0, 1), 'ERROR': (0, 0), 'MESSAGE': (0, 0), 'PEEK': (1, 1),
    'POKE': (2, 2), 'GLIDE': (5, 5),
    'SPRITE': (1, 6), 'SHAPE': (1, 3), 'HIT': (2, 2), 'JOY': (2, 2), 'SOUND': (2, 4), 'PLOT': (2, 3), 'LINE': (4, 5), 'MOVESPRITE': (4, 5),
    '_GETLINE': (4, 4), '_PUTLINE': (4, 4), '(ALIAS)': (2, 2), '(INDEXKEY)': (2, 2), 'NEXTKEY': (0, 0), '_TEXTFILE': (3, 3),
}
FUNCTION_NO = {n: i for i, n in enumerate(FUNCTIONS)}
SAME_FUNCTION = {'RTRIM': 'TRIM', 'SUBS': 'SUBSTR', 'REPL': 'REPLICATE', 'RECCOUNT': 'LASTREC', 'FIELDNAME': 'FIELD'}

# Functions written in Ketch itself: compiler/library/name.prg is added to a program that uses one, as a file on the disk.
# Least and most arguments, which of them is the name of a function of the program (or 0), and what the file is called on the
# disk: the name of the program, and this. (The offsets in it are those of one program, so two programs can't share it)
LIBRARY = {'ACHOICE': (5, 9, 7, '-AC'), 'DBEDIT': (0, 12, 6, '-DB'), 'AFIELDS': (1, 4, 0, '-AF'),
           '_MENU': (1, 4, 0, '-MN'), '_BOX': (5, 5, 0, '-BX'), '_COLOR': (1, 1, 0, '-CO'), '_SCREEN': (6, 6, 0, '-SS'), '_EVAL': (0, 2, 0, '-EV'), '_SCAN': (2, 2, 0, '-SC'), '_TRANSL': (2, 2, 0, '-TR'),
           'TONE': (2, 2, 0, '-TO'), 'CMONTH': (1, 1, 0, '-CM'), 'CDOW': (1, 1, 0, '-CW'), 'STUFF': (4, 4, 0, '-SF'), 'STRTRAN': (2, 3, 0, '-SN'), 'SQRT': (1, 1, 0, '-SQ')}
# SET COLOR: the letters of Clipper, and the colours of the C64 that come nearest; the second with + behind it
COLOURS = {'N': (0, 11), 'B': (6, 14), 'G': (5, 13), 'BG': (3, 3), 'R': (2, 10), 'RB': (4, 4), 'GR': (9, 7), 'W': (15, 1)}
COLOURS['GB'], COLOURS['BR'], COLOURS['RG'] = COLOURS['BG'], COLOURS['RB'], COLOURS['GR']

# Settings of Clipper that need no code: what the C64 does anyway. The others are an error, and this tells why
NO_CODE = {'SCOREBOARD': 'ON OFF', 'BELL': 'ON OFF', 'EXCLUSIVE': 'ON OFF', 'CONFIRM': 'ON', 'ESCAPE': 'ON', 'INTENSITY': 'ON', 'CENTURY': 'ON', 'WRAP': 'ON',
           'DELIMITERS': 'OFF', 'UNIQUE': 'OFF', 'FIXED': 'OFF', 'ALTERNATE': 'OFF'}
WHY_NOT = {'CONFIRM': 'a full field waits for RETURN', 'ESCAPE': 'RUN/STOP always leaves a form', 'CENTURY': 'years always have four digits', 'WRAP': 'a menu always goes round'}
# What the borders of @ ... BOX can be without the library: single and double lines, from the top left corner, clockwise
BOXES = {'┌─┐│┘─└│': 0, '╔═╗║╝═╚║': 1}

OPS = ('QUIT INT INTW NUM TEXT TRUE FALSE VAR STORE PRIVATE PUBLIC PARAMS REF JMP JF AND OR ADD SUB MUL '
       'DIV MOD NEG NOT EQ NE LT LE GT GE SAME IN CALL DO RET RETN FUNC PRINT NL SPC POP ADDI DUP '
       'FORTEST TESTCALL AT GET READ BOX CLEARBOX CLS PROMPT MENU WAIT USE CLOSE GO TOP BOTTOM SKIP APPEND '
       'REPLACE DELETE RECALL COMMIT INDEX SETINDEX NOINDEX SEEK REINDEX ORDER SETTING FILTER LOCATE CONTINUE '
       'SETFOUND PACK LVAR LSTORE LADDI LREF ONCE OPT FIELD AREA SELECT ALIAS CLOSEALL PRINTER SAYAT ROUTE '
       'DIM ELEM ESTORE EREF GETVAL MACRO KEYBOARD SETKEY FILES RELATION CALLV RUN SEQ SEQEND BREAK').split()
OP = {n: i for i, n in enumerate(OPS)}
# What FILES does (runtime/files.h), and how many values it takes from the stack
FILES = {'NEW_FIELDS': (0, 3), 'NEW_FROM': (1, 1), 'NEW_SAME': (2, 1), 'NEW_LIST': (3, 1), 'FILE_ERASE': (4, 1), 'FILE_RENAME': (5, 2),
         'FILE_COPY': (6, 2), 'COPY_BEGIN': (9, 3), 'COPY_RECORD': (10, 1), 'COPY_END': (11, 1), 'APPEND_BEGIN': (12, 1), 'APPEND_RECORD': (13, 1), 'APPEND_END': (14, 0)}
TEXT_FILE = ['READ', 'WRITE', 'PUT', 'GET', 'KEEP', 'END', 'ENDWRITE']         # as in runtime/textfile.h
COMPARE = {'=': 'EQ', '==': 'SAME', '<>': 'NE', '#': 'NE', '!=': 'NE', '<': 'LT', '<=': 'LE', '>': 'GT',
           '>=': 'GE', '$': 'IN'}

# Statements of Summer '87 that are not there yet: a clear message is better than "syntax error"
LATER = set('''CALL CANCEL
DIR DISPLAY FIND INPUT JOIN LABEL LIST 
RELEASE REPORT SORT TOTAL TYPE
UNLOCK UPDATE'''.split())
KEYWORDS = '''IF ELSEIF ELSE ENDIF DO ENDDO ENDCASE FOR NEXT LOOP EXIT CASE OTHERWISE PROCEDURE FUNCTION RETURN PARAMETERS
PRIVATE PUBLIC STORE QUIT APPEND CLEAR CLOSE COMMIT DELETE GO GOTO MENU READ RECALL REPLACE SKIP USE WAIT INDEX REINDEX SEEK SET
LOCATE CONTINUE COUNT SUM AVERAGE PACK LOCAL STATIC SELECT EJECT DECLARE KEYBOARD ACCEPT CREATE COPY ERASE RENAME ZAP RUN BEGIN BREAK RECOVER END ENDSEQUENCE TEXT SAVE RESTORE EXTERNAL'''.split() + sorted(LATER)


class Error(Exception):
    def __init__(self, text, file=''):
        super().__init__(text)
        self.file = file                # '': the main program


TOKEN = re.compile(r'''\s*(?:
      (?P<num>\d+\.\d+|\.\d+|\d+)
    | (?P<logic>\.(?:AND|OR|NOT|T|F|Y|N)\.)
    | (?P<name>[A-Z_][A-Z0-9_]*)
    | (?P<text>"[^"]*"|'[^']*')
    | (?P<op><>|<=|>=|!=|:=|==|\*\*|->|\?\?|[-+*/%=<>\#$!(),?@&\[\]^:.])
    )''', re.I | re.X)


# [ ] behind one of these is a text, behind another name the number of an element
BEFORE_TEXT = [('name', w) for w in ('SAY', 'PICTURE', 'WITH', 'TO', 'PROMPT', 'WAIT', 'SEEK', 'RETURN', 'STORE', 'CASE', 'IF', 'FOR', 'WHILE')]


def tokenize(line):
    """[(kind, value)]: names in upper case and 10 characters, as in Clipper"""
    out, i = [], 0
    while line[i:].strip():
        if line[i:].lstrip().startswith('&&'):
            break
        m = TOKEN.match(line, i)
        if not m:
            raise Error('what is this: ' + line[i:].strip()[:20])
        kind, v = m.lastgroup, m[m.lastgroup]
        i = m.end()
        if kind == 'op' and v == '[' and (not out or (out[-1][0] not in ('name', 'tail') and out[-1][1] != ')') or out[-1] in BEFORE_TEXT):
            end = line.find(']', i)
            if end < 0:
                raise Error('] is missing')
            kind, v, i = 'text', line[i:end], end + 1
        elif kind == 'text':
            v = v[1:-1]
        elif kind in ('name', 'logic'):
            v = v.upper()
        if kind == 'logic':
            kind = 'op' if v in ('.AND.', '.OR.', '.NOT.') else 'logic'
        if kind == 'op' and v == '!':
            v = '.NOT.'
        out.append((kind, v))
        # &name.more is the text in name with more behind it; the point alone only ends the name. (Here, because the tokens don't tell
        # if there was a blank)
        if kind == 'name' and out[-2:-1] == [('op', '&')] and not re.match(r'\.(AND|OR|NOT)\.', line[i:], re.I):
            m = re.match(r'\.(\w*)', line[i:], re.A)
            if m:
                out.append(('tail', m[1].upper()))
                i += m.end()
    return out


def load_source(path):
    """The text of a .prg: UTF-8, or as DOS wrote it: code page 437, with Ctrl-Z at the end"""
    data = open(path, 'rb').read()
    try:
        text = data.decode('utf-8')
    except UnicodeDecodeError:
        text = data.decode('cp437')
    return text.replace('\r\n', '\n').replace('\r', '\n').split('\x1a')[0]


def read_source(text):
    """(line number, text) of every statement; ; at the end continues on the next line. A line between TEXT and ENDTEXT
    comes as it is, with a 0 in front"""
    joined, start, text_from = '', 0, 0
    for n, line in enumerate(text.split('\n'), 1):
        line = line.rstrip('\r\x1a ')
        if text_from:
            if re.match(r'\s*ENDT(E|EX|EXT)?\b', line, re.I):
                text_from = 0
            else:
                yield n, '\0' + line.expandtabs()
            continue
        if not joined and re.match(r'\s*TEXT\s*(&&.*)?$', line, re.I):
            text_from = n
            continue
        if not joined:
            start = n
            if line.lstrip().startswith('*') or re.match(r'\s*NOTE\b', line, re.I):
                continue
        # (a comment behind a ; is allowed)
        bare = re.sub(r'''^((?:"[^"]*"|'[^']*'|(?!&&)[^"'])*)&&.*''', r'\1', line).rstrip()
        if bare.endswith(';'):
            joined += bare[:-1] + ' '
            continue
        yield start, joined + line
        joined = ''
    if joined:
        yield start, joined
    if text_from:
        yield text_from, 'TEXT'                         # (an error)


class Compiler:
    def __init__(self, text, find=lambda name: None, name='PROGRAM', taken=()):
        """find(name): the text of name.prg, or None: for DO name and SET PROCEDURE TO name.
        name: of the program, for the file with its line numbers
        taken: files that other programs on the same disk have"""
        self.source, self.find, self.first_name, self.taken = text, find, name, taken
        self.name = re.sub('[^A-Z0-9_-]', '', name.upper())[:12] or 'PROGRAM'
        self.code = bytearray()
        self.names = {}                 # variable -> number
        self.lines = []                 # (offset in the code, line), for this file
        self.files = []                 # the source files: dict(name, start: offset in the code, lines, disk: on the disk?)
        self.memory_files = []          # SET PROCEDURE TO: still to be compiled
        self.functions = set()          # called as NAME()
        self.blocks = []                # open IF, DO ...
        self.procs = {'': 0}            # name -> number; '' is the main program
        self.starts = {0: 0}            # number -> offset
        self.proc_line = {}             # where a procedure is used first, for the message
        self.listing = []
        self.in_function = False
        self.frames = {}                # number of a procedure -> (how many LOCALs, parameters)
        self.loose, self.publics = {}, set()
        self.arrays_only = False        # DECLARE
        self.uses = 0                   # how many times USE opens a table
        self.outside = ''               # a condition that is calculated when the procedure can have ended
        self.n_statics = self.local_uses = 0
        self.readvar = self.nameless = False    # is the name of a GET asked for? Is there one with a LOCAL whose name we left out?
        self.careful = self.loose_counters = False      # see counter()
        self.pool, self.pool_refs = False, []   # is there a reserve for macros with more than a name? See add_pool()
        self.windows = 0                        # how many SAVESCREEN()s
        self.messages = False                   # does this file have PROMPT ... MESSAGE? Then its menus are those of compiler/library/_menu.prg
        self.head_end = 0                       # where the code ends that the compiler puts before the program
        self.extra = False                      # ... or KETCH.EXTRA (SAVE SCREEN, ALIAS() ...)?
        self.sequences = self.appends_text = self.reread = False        # see record_again()
        self.textfile = False                   # ... or KETCH.TEXT (SDF, DELIMITED)?
        self.game = False                       # does it need KETCH.GAME (sprites, lines ...) on the disk?
        self.begin_proc('')

    # ---- Writing p-code ----

    def emit(self, op, *args):
        self.code.append(OP[op])
        self.code += bytes(args)

    def emit_jump(self, op, to=0):
        """Returns the place of the address, for patch()"""
        self.code.append(OP[op])
        at = len(self.code)
        self.code += to.to_bytes(2, 'little')
        return at

    def patch(self, at):
        self.code[at:at + 2] = len(self.code).to_bytes(2, 'little')

    def name_no(self, name):
        name = name[:10]
        if name not in self.names:
            if len(self.names) == 248:                  # (the others are for alias())
                raise Error('more than 248 names of variables')
            self.names[name] = len(self.names)
        return self.names[name]

    # A variable is a number here: up to 253 the number of a name, which is looked up while the program runs
    # (PRIVATE, PUBLIC, a field); from 256 on a LOCAL, whose place is known already.

    def var(self, name):
        name = name[:10]
        if name in self.locals:
            if self.outside:
                raise Error('a LOCAL (%s) cannot be used in %s' % (name, self.outside))
            self.local_uses += 1
            return 256 + self.locals[name]
        if name in self.statics:
            return self.name_no(self.statics[name])
        self.used.add(name)
        return self.name_no(name)

    def alias(self, name):
        """An alias is the number of a name too. A to F: the areas 1 to 6"""
        return 254 - 'ABCDEF'.index(name) if name in tuple('ABCDEF') else self.name_no(name)

    def new_local(self, name):
        if self.n_locals == 100:
            raise Error('more than 100 LOCALs')
        self.locals[name] = self.n_locals
        self.n_locals += 1
        return 256 + self.locals[name]

    def load(self, v):
        self.emit('LVAR', v - 256) if v > 255 else self.emit('VAR', v)

    def store(self, v):
        self.emit('LSTORE', v - 256) if v > 255 else self.emit('STORE', v)

    def add(self, v, n):
        self.emit('LADDI', v - 256, n) if v > 255 else self.emit('ADDI', v, n)

    def reference(self, v):
        self.emit('LREF', v - 256) if v > 255 else self.emit('REF', v)

    def assigned(self, name):
        """For the warnings: this procedure changes a variable that it hasn't declared"""
        name = name[:10]
        if self.proc and name not in self.declared and name not in self.locals and name not in self.statics:
            self.loose.setdefault((self.proc, name), (self.files[-1]['name'], self.line))

    def proc_no(self, name):
        name = name[:10]
        if name not in self.procs:
            if len(self.procs) == 255:
                raise Error('more than 254 procedures')
            self.procs[name] = len(self.procs)
            self.proc_line[name] = self.files[-1]['name'], self.line
        return self.procs[name]

    def number(self, text):
        whole, _, frac = text.partition('.')
        if len(frac) > 6:
            raise Error('more than 6 decimals: ' + text)
        v, dec = int((whole + frac) or '0'), len(frac)
        if v > 0x7fffffff:
            raise Error('number too big: ' + text)
        if dec or v > 32767:
            self.emit('NUM', dec << 4 | dec, *v.to_bytes(4, 'little'))
        elif v > 255:
            self.emit('INTW', *v.to_bytes(2, 'little'))
        else:
            self.emit('INT', v)

    # ---- Reading a statement ----

    def peek(self, k=0):
        return self.toks[self.i + k] if self.i + k < len(self.toks) else ('end', '')

    def take(self):
        t = self.peek()
        self.i += 1
        return t

    def is_op(self, *ops):
        k, v = self.peek()
        return k == 'op' and v in ops

    def expect(self, op):
        if not self.is_op(op):
            raise Error('%s expected%s' % (op, ', not ' + self.peek()[1] if self.peek()[1] else ''))
        self.i += 1

    def take_name(self):
        k, v = self.take()
        if k != 'name':
            raise Error('a name is expected')
        return v

    def word(self, w, k=0):
        """Is the token this keyword? Four letters are enough, as in dBASE"""
        t, v = self.peek(k)
        return t == 'name' and (v == w or (len(v) >= 4 and w.startswith(v)))

    # ---- Expressions: each leaves one value on the stack ----
    # One function per level, each calling the next tighter one. .AND. and .OR. don't calculate
    # their right side when the left one decides.

    def expr(self):
        self.depth += 1
        if self.depth > 12:
            raise Error('too many ( ) inside each other')
        self.and_expr()
        while self.is_op('.OR.'):
            self.i += 1
            at = self.emit_jump('OR')
            self.and_expr()
            self.patch(at)
        self.depth -= 1

    def and_expr(self):
        self.not_expr()
        while self.is_op('.AND.'):
            self.i += 1
            at = self.emit_jump('AND')
            self.not_expr()
            self.patch(at)

    def not_expr(self):
        if self.is_op('.NOT.'):
            self.i += 1
            self.not_expr()
            self.emit('NOT')
        else:
            self.relation()

    def relation(self):
        self.sum()
        while self.is_op(*COMPARE):
            op = self.take()[1]
            self.sum()
            self.emit(COMPARE[op])

    def sum(self):
        self.term()
        while self.is_op('+', '-'):
            op = self.take()[1]
            self.term()
            self.emit('ADD' if op == '+' else 'SUB')

    def term(self):
        self.unary()
        while self.is_op('*', '/', '%'):
            op = self.take()[1]
            self.unary()
            self.emit({'*': 'MUL', '/': 'DIV', '%': 'MOD'}[op])
        if self.is_op('**', '^'):
            raise Error('** is not there yet')

    def unary(self):
        if self.is_op('-'):
            self.i += 1
            self.unary()
            self.emit('NEG')
        elif self.is_op('+'):
            self.i += 1
            self.unary()
        else:
            self.primary()

    def primary(self):
        kind, v = self.take()
        if kind == 'num':
            self.number(v)
        elif kind == 'text':
            self.text_value(v)
        elif kind == 'proc':
            if v[:10] not in self.own:
                self.functions.add(v[:10])
            self.emit('INT', self.proc_no(v))
        elif kind == 'logic':
            self.emit('TRUE' if v in ('.T.', '.Y.') else 'FALSE')
        elif kind == 'op' and v == '(':
            self.expr()
            self.expect(')')
        elif kind == 'name' and self.is_op('('):
            self.i += 1
            self.call(v)
        elif kind == 'name':
            if self.is_op('['):
                self.element(v)
                return self.emit('ELEM')
            if self.is_op('->'):
                self.i += 1
                if v in ('M', 'MEMVAR'):                # the variable, even if there is a field with that name
                    v = self.take_name()
                    if self.is_op('['):
                        self.element(v, True)
                        return self.emit('ELEM')
                    return self.emit('OPT', self.name_no(v))
                return self.emit('FIELD', self.alias(v), self.name_no(self.take_name()))
            self.load(self.var(v))
        elif kind == 'op' and v == '&':
            self.macro_value()
        else:
            raise Error('a value is expected%s' % (', not ' + v if v else ' here'))

    def text_value(self, v):
        """A text. &name in it, or &name., is replaced by the text in that variable, as in Summer '87. If there is no such variable, or
        there is something else in it, it stays as it is ("R&D")"""
        def literal(t):
            data = t.encode('cp437', 'replace')
            if len(data) > 255:
                raise Error('text longer than 255')
            self.emit('TEXT', len(data), *data)
        at = pieces = 0
        for m in re.finditer(r'&([A-Z_]\w*)\.?', v, re.I | re.A):
            name = m[1].upper()[:10]
            if m.start() > at:
                literal(v[at:m.start()])
                if pieces:
                    self.emit('ADD')
                pieces += 1
            no = self.var(name) if name in self.locals else self.name_no(self.statics.get(name, name))
            load = lambda: self.load(no) if no > 255 else self.emit('OPT', no)
            load()
            self.emit('FUNC', FUNCTION_NO['VALTYPE'], 1)
            literal('C')
            self.emit('SAME')
            other = self.emit_jump('JF')
            load()
            out = self.emit_jump('JMP')
            self.patch(other)
            literal(m[0])
            self.patch(out)
            if pieces:
                self.emit('ADD')
            pieces += 1
            at = m.end()
        if at < len(v) or not pieces:
            literal(v[at:])
            if pieces:
                self.emit('ADD')

    def macro_text(self):
        """Behind &: the text in a variable, and what is glued to it: &name.more"""
        if self.is_op('('):
            raise Error('& works with the name of a variable only')
        self.load(self.var(self.take_name()))
        if self.peek()[0] == 'tail':
            more = self.take()[1]
            if more:
                self.text(more)
                self.emit('ADD')

    def macro_value(self):
        """&name in a value. A name in it is found at once (MACRO); another text is translated on the C64, by compiler/library/_transl.prg:
        __Value() in add_pool(). &(value) always goes that way"""
        in_library = self.files[-1].get('library')
        if self.is_op('('):
            if in_library:
                raise Error('& works with the name of a variable only')
            self.i += 1
            self.expr()
            self.expect(')')
            return self.evaluate()
        at = self.i
        self.skip_macro()
        if in_library or self.is_op('[', '->', '('):
            self.i = at
            self.macro()
            self.emit('VAR', 255)
            if self.is_op('['):                         # the name of an array is in it
                self.index()
                self.emit('ELEM')
            return
        self.i = at
        self.macro_text()
        self.pool_call('__VALUE')

    def pool_call(self, name):
        """__Value(text) and __Type(text): see add_pool()"""
        self.library(name, 1)

    def evaluate(self, n=1):
        """The text on the stack is translated, if it wasn't yet, and calculated. n = 0: that of SET FILTER, for the selected table"""
        self.library('_EVAL', n)
        self.emit('POP')
        self.emit('CALL', self.proc_no('(MACRO)'), 0)

    def add_pool(self):
        """Room in the p-code that is always in memory, where _TRANSL() writes what it makes. It is a procedure: a jump, which _EVAL() lets go to one
        of the expressions behind it. As a file of its own with the name &: for an error in it report.h tells where the macro stands. With it: what
        &name and TYPE(name) call
        """
        self.compile_file('&', POOL_CODE, False, True)
        self.lines.append((len(self.code), 1))
        n = self.proc_no('(MACRO)')
        self.starts[n], self.frames[n] = len(self.code), (0, 0)
        self.pool_at = len(self.code)
        self.emit_jump('JMP')
        self.code += bytes(POOL - 3)                    # (QUIT)

    def for_library(self, name):
        """What only _eval.prg, _scan.prg and _transl.prg ask for. True: it was one of these"""
        if name == '_OP':                               # _OP("ADD"): the number of an instruction, as a character
            op = self.take()[1]
            self.emit('TEXT', 1, OP[op])
        elif name == '_FN':                             # _FN("VAL"): ... of a function
            self.emit('TEXT', 1, FUNCTION_NO[self.take()[1]])
        elif name == '_PROC':                           # ... of a procedure
            f = self.take()[1]
            self.emit('TEXT', 1, self.proc_no(f))
        elif name == '_POOL':                           # its address (filled in by link()), and its size
            self.pool_refs.append(len(self.code) + 2)
            self.emit('NUM', 0, 0, 0, 0, 0)
        elif name == '_POOLSIZE':
            self.number(str(POOL))
        elif name == '_RUN':
            self.emit('CALL', self.proc_no('(MACRO)'), 0)
        elif name == '_TABLE':                          # _TABLE(k): the names of the functions, in pieces; an empty one ends it
            k = self.hidden(97)
            self.expr()
            self.store(k)
            out = []
            for i, piece in enumerate(self.function_table(), 1):
                self.load(k)
                self.emit('INT', i)
                self.emit('EQ')
                other = self.emit_jump('JF')
                self.emit('TEXT', len(piece), *piece)
                out.append(self.emit_jump('JMP'))
                self.patch(other)
            self.text('')
            for at in out:
                self.patch(at)
        else:
            return False
        self.expect(')')
        return True

    def function_table(self):
        """For each function " NAME(", its number, and how many values it wants: least * 16 + most. 255: a function of the program"""
        entries = [(n, FUNCTION_NO[n], lo * 16 + hi) for n, (lo, hi) in FUNCTIONS.items() if n[0] not in '(_' and FUNCTION_NO[n] < FUNCTION_NO['GLIDE']]
        entries += [(n, FUNCTION_NO[f], FUNCTIONS[f][0] * 16 + FUNCTIONS[f][1]) for n, f in SAME_FUNCTION.items()]
        entries = [e for e in entries if e[0] not in self.own]
        entries += [(n, no, 255) for n, no in self.procs.items() if n and n[0] not in '(_' and n not in ('ACHOICE', 'DBEDIT', 'MAIN')]
        pieces = [b'']
        for n, no, how in entries:
            e = b' ' + n.encode() + b'(' + bytes((no, how))
            if len(pieces[-1]) + len(e) > 250:
                pieces.append(b'')
            pieces[-1] += e
        return pieces

    def do_external(self):
        """EXTERNAL name, ...: functions in files of their own that are only used in macros"""
        while True:
            name = self.take_name()[:10]
            if name not in self.own:
                self.functions.add(name)
            self.proc_no(name)
            if not self.is_op(','):
                break
            self.i += 1

    def skip_macro(self):
        self.take_name()
        self.i += self.peek()[0] == 'tail'

    def macro(self):
        """The name of a field or variable is in that text. The instruction after this has 255 for that name"""
        self.macro_text()
        if self.is_op('->', '('):
            raise Error('& works with a name only, not with a part of one')
        self.emit('MACRO')

    def element(self, name, memvar=False):
        """The array and the number behind it, between [ ], on the stack. memvar: M->name, so not a LOCAL"""
        v = self.name_no(name) if memvar else self.var(name)
        self.load(v) if v > 255 or (name[:10] in self.statics and not memvar) else self.emit('OPT', v)       # (never a field)
        self.index()

    def index(self):
        self.expect('[')
        self.expr()
        self.expect(']')

    def target(self):
        """What a value is stored in: the number of a variable, or for an element where it is in the line"""
        at = self.i
        if self.is_op('&'):
            self.i += 1
            self.skip_macro()
            if self.is_op('['):
                self.skip_brackets()
            return -1 - at
        if self.peek() in (('name', 'M'), ('name', 'MEMVAR')) and self.peek(1) == ('op', '->') and self.peek(3) != ('op', '['):
            self.i += 2                                 # M->name: the variable
            name = self.take_name()
            self.assigned(name)
            return self.name_no(name)
        name = self.take_name()
        if self.is_op('['):
            self.skip_brackets()
            return -1 - at
        self.assigned(name)
        return self.var(name)

    def skip_brackets(self):
        at = self.i
        self.expect('[')
        self.skip_expr()
        self.expect(']')
        return at

    def store_target(self, t):
        """The top of the stack goes to a target()"""
        if t >= 0:
            return self.store(t)
        if self.toks[-1 - t] == ('op', '&'):
            keep, self.i = self.i, -t
            self.skip_macro()
            array = self.is_op('[')
            self.i = -t
            if array:
                self.store(self.hidden(99))
            self.macro()
            if array:
                self.emit('VAR', 255)
                self.index()
                self.load(self.hidden(99))
            self.emit(*('ESTORE',) if array else ('STORE', 255))
            self.i = keep
            return
        self.store(self.hidden(99))
        keep, self.i = self.i, -1 - t
        self.element(self.take_name())
        self.load(self.hidden(99))
        self.emit('ESTORE')
        self.i = keep

    def arguments(self, end):
        """Values up to ')' or the end of the line; returns how many. end: is it that far?
        In DO ... WITH a variable alone is passed by reference, in a function with @ before it."""
        n = 0
        if end():
            return 0
        while True:
            name, after = self.peek(), self.peek(1)
            if self.is_op('@'):
                self.i += 1
                self.reference(self.var(self.take_name()))
            elif end.__name__ == 'line_end' and name[0] == 'name' and after in (('end', ''), ('op', ',')):
                self.i += 1
                self.reference(self.var(name[1]))
            else:
                self.expr()
            n += 1
            if not self.is_op(','):
                return n
            self.i += 1

    def call(self, name):
        def paren_end():
            return self.is_op(')')
        if name in ('IF', 'IIF'):                       # only one of the two values is calculated
            self.expr()
            self.expect(',')
            no = self.emit_jump('JF')
            self.expr()
            self.expect(',')
            out = self.emit_jump('JMP')
            self.patch(no)
            self.expr()
            self.patch(out)
            self.expect(')')
            return
        if name == 'ALLTRIM' and name not in self.own:
            self.expr()
            self.emit('FUNC', FUNCTION_NO['TRIM'], 1)
            self.emit('FUNC', FUNCTION_NO['LTRIM'], 1)
            return self.expect(')')
        if name in ('LEFT', 'RIGHT', 'MOD') and name not in self.own:       # these are others in disguise
            self.expr()
            self.expect(',')
            if name == 'LEFT':                          # SUBSTR(s, 1, n)
                self.emit('INT', 1)
                self.expr()
            elif name == 'RIGHT':                       # SUBSTR(s, -n, n)
                at = self.i
                self.expr()
                self.emit('NEG')
                self.i = at
                self.expr()
            else:                                       # (a % b + b) % b: the sign of b, as MOD() of Clipper has it. (% has that of a)
                at = self.i
                for op in 'MOD', 'ADD', 'MOD':
                    self.i = at
                    self.expr()
                    self.emit(op)
            if name != 'MOD':
                self.emit('FUNC', FUNCTION_NO['SUBSTR'], 3)
            return self.expect(')')
        if name in ('ISCOLOR', 'INDEXEXT') and name not in self.own:
            self.expect(')')
            return self.emit('TRUE') if name == 'ISCOLOR' else self.text('.64X')
        if name == 'SCROLL' and name not in self.own:
            start = len(self.code)
            self.emit('INT', 3)
            for _ in range(4):
                self.expr()
                self.expect(',')
            if self.peek() == ('num', '0') and self.peek(1) == ('op', ')'):
                self.i += 2
                self.emit('CLEARBOX')                   # 0 lines: only make it empty. The 3 is what it gives
                return
            self.expr()
            self.expect(')')
            return self.library('_SCREEN', 6)
        if name in ('SAVESCREEN', 'RESTSCREEN') and name not in self.own:
            save, at = name == 'SAVESCREEN', self.i
            array = self.window_array(at) if save else 0
            self.emit('INT', 1 if save else 2)
            self.i = at
            for k in range(4):
                self.expr()
                if k < 3 or not save:
                    self.expect(',')
            self.load(array) if save else self.expr()
            self.expect(')')
            self.library('_SCREEN', 6)
            if save:
                self.emit('POP')
                self.load(array)
            return
        if name in ('ALIAS', 'INDEXKEY') and name not in self.own:
            self.room_for_text()
            if self.is_op(')') and name == 'ALIAS':
                self.emit('INT', 0)
            else:
                self.expr()
            self.expect(')')
            self.extra = True
            return self.emit('FUNC', FUNCTION_NO['(%s)' % name], 2)
        if name == 'INKEY' and name not in self.own and self.peek()[0] == 'num' and '.' in self.peek()[1] and self.peek(1) == ('op', ')'):
            return self.short_wait()
        if name == 'TYPE' and name not in self.own and self.peek()[0] == 'text' and self.peek(1) == ('op', ')') and '&' not in self.peek()[1]:
            inner = tokenize(self.peek()[1])
            if len(inner) != 1 or inner[0][0] != 'name':        # M->name, and an element: the kind of that value
                memvar = [t[1] for t in inner[:2]] in (['M', '->'], ['MEMVAR', '->'])
                rest = inner[2:] if memvar else inner
                if not rest or rest[0][0] != 'name' or not (len(rest) == 1 or (rest[1] == ('op', '[') and rest[-1] == ('op', ']'))):
                    raise Error('TYPE() wants the name of a field or variable, not ' + (self.peek()[1] or 'an empty text'))
                keep, self.toks, self.i = (self.toks, self.i + 2), inner, 0
                self.primary()
                self.end_of_line()
                self.toks, self.i = keep
                return self.emit('FUNC', FUNCTION_NO['VALTYPE'], 1)
        if name == 'WAITSCREEN' and name not in self.own:               # the loop itself, so nothing is called or loaded:
            self.expect(')')                                            # DO WHILE PEEK(53266) < 232
            at = len(self.code)
            self.emit('NUM', 0, *(53266).to_bytes(4, 'little'))
            self.emit('FUNC', FUNCTION_NO['PEEK'], 1)
            self.emit('INT', 232)
            self.emit('LT')
            out = self.emit_jump('JF')
            self.emit_jump('JMP', at)
            self.patch(out)
            return self.emit('INT', 0)
        name = SAME_FUNCTION.get(name, name)
        if name == '_ROOM':                             # for the library
            self.expect(')')
            return self.room_for_text()
        if name == 'TYPE' and name not in self.own and self.pool and not self.outside and not self.files[-1].get('library') and not (self.peek()[0] == 'text' and self.peek(1) == ('op', ')')):
            self.expr()                                 # an expression has a kind too
            self.expect(')')
            return self.pool_call('__TYPE')
        if name in FUNCTIONS and name not in self.own:
            start = len(self.code)
            if self.is_op('@'):
                raise Error('@ is only for your own functions')
            n = self.arguments(paren_end)
            self.expect(')')
            if name == 'ADIR' and not n:                # all files
                self.text('*')
                n = 1
            lo, hi = FUNCTIONS[name]
            if not lo <= n <= hi:
                raise Error('%s() has %s argument%s' % (name, lo if lo == hi else '%d to %d' % (lo, hi), '' if hi == 1 else 's'))
            t = self.toks[self.i - 4:self.i]
            if name == 'ROUND' and t[:2] == [('op', ','), ('op', '-')] and t[2][0] == 'num' and t[2][1] in tuple('123456789'):
                del self.code[-3:]                      # ROUND(x, -2) is ROUND(INT(x) / 100, 0) * 100
                self.emit('FUNC', FUNCTION_NO['INT'], 1)
                self.number('1' + '0' * int(t[2][1]))
                self.emit('DIV')
                self.emit('INT', 0)
                self.emit('FUNC', FUNCTION_NO[name], n)
                self.number('1' + '0' * int(t[2][1]))
                return self.emit('MUL')
            self.emit('FUNC', FUNCTION_NO[name], n)
            self.readvar |= name == 'READVAR'
            self.game |= FUNCTION_NO['GLIDE'] <= FUNCTION_NO[name] < FUNCTION_NO['_GETLINE']
            self.extra |= FUNCTION_NO[name] >= FUNCTION_NO['_GETLINE']
            return
        if self.files[-1].get('library') and self.for_library(name):
            return
        if name == '_CALL':                             # for the library: _CALL(values, number of the function)
            n = self.arguments(paren_end)
            self.expect(')')
            return self.emit('CALLV', n - 1)
        library = name in LIBRARY and name not in self.own and self.find(name) is None
        if library:
            self.name_to_number(LIBRARY[name][2])
        if name[:10] not in self.own:
            self.functions.add(name[:10])               # (it can be in a file that comes later)
        n = self.arguments(paren_end)
        self.expect(')')
        if library:
            lo, hi = LIBRARY[name][:2]
            if not lo <= n <= hi:
                raise Error('%s() has %d to %d arguments' % (name, lo, hi))
            if name == 'DBEDIT':                        # the lines and the footings (9 to 12) are always the same here
                while n > 8:
                    self.emit('POP')
                    n -= 1
        self.emit('CALL', self.proc_no(name), n)

    def library(self, name, n):
        """Call a function of compiler/library that has no name for the user. Its values are on the stack"""
        self.functions.add(name)
        self.emit('CALL', self.proc_no(name), n)

    def room_for_text(self):
        """A new text of 204 blanks, that a function of KETCH.EXTRA fills and makes shorter"""
        self.emit('INT', 204)
        self.emit('FUNC', FUNCTION_NO['SPACE'], 1)

    def window_array(self, at):
        """SAVESCREEN(t, l, b, r) gives an array with a text for each line, and one in front. The array is a LOCAL of this procedure without a name,
        one for each place where SAVESCREEN() stands. So it is gone when the procedure ends, and in a loop it is the same one"""
        if self.outside:
            raise Error('SAVESCREEN() cannot be used in ' + self.outside)
        self.windows += 1
        array = self.hidden(1000 + self.windows)
        self.local_uses += 1
        ends = []
        self.i = at
        for k in range(3):                              # b - t + 2
            ends.append(self.i)
            self.skip_expr()
            self.expect(',')
        self.i = ends[2]
        self.expr()
        self.i = ends[0]
        self.expr()
        self.emit('SUB')
        self.emit('INT', 2)
        self.emit('ADD')
        self.emit('DIM', array - 256, 2)
        return array

    def do_save(self):
        """SAVE SCREEN [TO name]"""
        if not self.words('SCREEN'):
            raise Error('SAVE TO is not there yet: use a table with one record')
        if self.words('TO'):
            to = self.target()
            end = self.i
            keep, self.toks = self.toks, tokenize('0, 0, 24, 79)')
            array = self.window_array(0)
            self.toks, self.i = keep, end
        else:                                           # one for the whole program
            to = None
            array = self.name_no('(SCREEN)')
            self.emit('INT', 26)
            self.emit('PUBLIC', array)
            self.emit('DIM', array, 1)
        self.whole_screen(1, lambda: self.load(array) if array > 255 else self.emit('OPT', array))
        if to is not None:
            self.load(array)
            self.store_target(to)

    def do_restore(self):
        if not self.words('SCREEN'):
            raise Error('RESTORE FROM is not there yet: use a table with one record')
        if self.words('FROM'):
            self.whole_screen(2, self.expr)
        else:
            self.whole_screen(2, lambda: self.emit('OPT', self.name_no('(SCREEN)')))

    def whole_screen(self, what, array):
        for n in what, 0, 0, 24, 79:
            self.emit('INT', n)
        array()
        self.library('_SCREEN', 6)
        self.emit('POP')

    def short_wait(self):
        """INKEY(0.5): INKEY() itself only knows whole seconds"""
        if self.outside:
            raise Error('INKEY() with a part of a second cannot be used in ' + self.outside)
        start, key = self.hidden(97), self.hidden(96)
        self.local_uses += 1
        self.emit('FUNC', FUNCTION_NO['SECONDS'], 0)
        self.store(start)
        top = len(self.code)
        self.emit('FUNC', FUNCTION_NO['INKEY'], 0)
        self.store(key)
        self.load(key)
        self.emit('INT', 0)
        self.emit('EQ')
        out = [self.emit_jump('JF')]
        self.emit('FUNC', FUNCTION_NO['SECONDS'], 0)
        self.load(start)
        self.emit('SUB')
        self.emit('FUNC', FUNCTION_NO['ABS'], 1)        # (at midnight the clock begins again)
        self.number(self.take()[1])
        self.emit('LT')
        out.append(self.emit_jump('JF'))
        self.emit_jump('JMP', top)
        for at in out:
            self.patch(at)
        self.load(key)
        self.expect(')')

    def name_to_number(self, k):
        """Argument k of the call that begins here is the name of a function: its number goes to ACHOICE() and DBEDIT()"""
        i, depth, n = self.i, 0, 1
        while k and self.toks[i:i + 1]:
            t = self.toks[i]
            if n == k and not depth:
                behind = self.toks[i + 1:i + 2]
                if t[0] == 'text' and t[1].strip() and behind in ([('op', ',')], [('op', ')')]):
                    f = re.match(r'(\w+)(\(\))?$', t[1].strip())
                    if not f:
                        raise Error('not the name of a function: ' + t[1])
                    self.toks[i] = 'proc', f[1].upper()
                elif t[0] in ('name', 'op') and t != ('op', ')'):
                    raise Error('the name of the function must be a text between quotes here')
                return
            depth += (t in (('op', '('), ('op', '['))) - (t in (('op', ')'), ('op', ']')))
            if depth < 0:
                return
            n += t == ('op', ',') and not depth
            i += 1

    # ---- Statements ----

    def end_of_line(self):
        if self.peek()[0] != 'end':
            raise Error('not expected here: ' + self.peek()[1])

    def defined(self, text):
        """The names of the procedures and functions in a source"""
        found = (re.match(r'\s*(?:FUNC\w*|PROC\w*)\s+(\w+)\s*(?:\([^)]*\)\s*)?(?:&&.*)?$', line, re.I) for _, line in read_source(text))
        return {m[1].upper()[:10] for m in found if m}

    def has_help(self):
        """Clipper begins with SET KEY 28 TO HELP. So does a program with a PROCEDURE Help here, if it takes the three values that a key gives"""
        text = [self.source, self.find('HELP')] + [self.find(m[1].upper()) for m in re.finditer(r'^\s*SET\s+PROC\w*\s+TO\s+(\w+)', self.source, re.I | re.M)]
        for k, t in enumerate(text):
            inside = k == 1 and not re.match(r'(\s*(\*.*)?\n)*\s*PROC', t or '', re.I)          # (a file help.prg can begin without PROCEDURE)
            for _, line in read_source(t or ''):
                m = re.match(r'\s*(?:PROC\w*|FUNC\w*)\s+(\w+)\s*(\([^)]*\))?', line, re.I)
                if m:
                    inside = m[1].upper() == 'HELP' and line.lstrip()[0] in 'Pp'
                m = m if m and m[2] else re.match(r'(\s*)(?:PARAM\w*)\s+(.*)', line, re.I)
                if inside and m:
                    return m[2].split('&&')[0].count(',') >= 2
        return False

    def set_key(self, name):
        """SETKEY, for the key whose number is on the stack: DO name WITH "", 0, READVAR(), each time that it is pressed"""
        def call():
            self.emit('TEXT', 0)
            self.emit('INT', 0)
            self.emit('FUNC', FUNCTION_NO['READVAR'], 0)
            self.emit('CALL', self.proc_no(name), 3)
        self.readvar = True
        self.emit('SETKEY', *self.aside(call).to_bytes(2, 'little'))

    def compile(self):
        """Returns what goes into the program; self.parts are the files for the disk: (name, contents)"""
        self.own = self.defined(self.source)            # so that a function can have the name of a built-in one
        self.compile_file('', self.source, False)
        done = set()
        while self.memory_files:
            name, text = self.memory_files.pop(0)
            if name not in done:
                done.add(name)
                self.compile_file(name, text, False)
        if self.pool:
            self.add_pool()
        # What is called and isn't there must be a file: it is loaded from the disk when it is called
        while True:
            missing = [name for name, n in self.procs.items() if n not in self.starts]
            if not missing:
                names, careful = self.nameless and self.readvar, self.loose_counters and self.uses > 0
                if names or (careful and not self.careful):         # once more, with the names of LOCALs in the GETs, or see counter()
                    return self.once_more(names, careful, self.pool, self.reread)
                if self.sequences and self.appends_text and not self.reread:
                    return self.once_more(self.readvar, self.careful, self.pool, True)
                return self.link()
            if {'(MACRO)', '__VALUE', '__TYPE'} & set(missing):                    # it needs the reserve
                return self.once_more(self.readvar, self.careful, True, self.reread)
            # (the last: the table of functions in it must have them all)
            name = next((n for n in missing if n != '_SCAN'), '_SCAN')
            text, on_disk, k, library = self.find(name), name, 2, False
            while on_disk + '.KP' in self.taken:        # (each program needs its own)
                on_disk = '%s-%d' % (name, k)
                k += 1
            if text is None and name in LIBRARY:
                text = open(os.path.join(ROOT, 'compiler', 'library', name.lower() + '.prg'), encoding='utf-8').read()
                on_disk = self.name[:10] + LIBRARY[name][3]
                library = True
            if text is None:
                file, line = self.proc_line[name]
                raise Error('line %d: no %s' % (line, 'function %s()' % name if name in self.functions else 'procedure ' + name), file)
            self.own |= self.defined(text)
            self.compile_file(name, text, True, library)
            self.files[-1]['on_disk'] = on_disk
            if self.memory_files:
                raise Error('SET PROCEDURE only works in the main program', name)
            if self.procs[name] not in self.starts:
                raise Error('there is no PROCEDURE %s in it' % name, name)

    def once_more(self, names, careful, pool, reread):
        self.__init__(self.source, self.find, self.first_name, self.taken)
        self.readvar, self.careful, self.pool, self.reread = names, careful, pool, reread
        return self.compile()

    def compile_file(self, name, text, disk, library=False):
        """A file on the disk can begin without PROCEDURE: then that code is the procedure with its name"""
        if len(self.files) == MAX_FILES:
            raise Error('more than %d files' % MAX_FILES)
        self.lines = []
        self.files.append(dict(name=name, start=len(self.code), lines=self.lines, disk=disk, library=library))
        self.messages = any(re.match(r'\s*(@.*\bPROM\w*\b.*\bMESS\w*\b|SET\s+MESS)', line, re.I) for _, line in read_source(text))
        help_key = not name and self.has_help()
        self.bare = True                                # no statement yet. False: there is one; None: a PROCEDURE has begun
        if name:
            self.begin_proc(name if disk else '')
            if disk:
                self.starts[self.proc_no(name)] = len(self.code)
        self.line = 0
        for self.line, line in read_source(text):
            try:
                in_text = line[:1] == '\0'
                self.toks, self.i, self.depth = [] if in_text else tokenize(line), 0, 0
                if not self.toks and not in_text:
                    continue
                if help_key and not self.word('PARAMETERS'):
                    help_key = False
                    self.emit('INT', 28)
                    self.set_key('HELP')
                    self.head_end = len(self.code)
                before = len(self.code)
                heading = (self.word('PROCEDURE') or self.word('FUNCTION')) and self.peek(1)[0] == 'name'
                if self.bare and not heading:
                    if name and not disk:
                        raise Error('a file for SET PROCEDURE must begin with PROCEDURE or FUNCTION')
                    self.bare = False
                if in_text:                             # a line between TEXT and ENDTEXT
                    self.emit('NL')
                    if line[1:]:
                        self.text_value(line[1:])
                        self.emit('PRINT')
                else:
                    self.statement()
                if len(self.code) > before:
                    self.lines.append((before, self.line))
            except Error as e:
                raise Error('line %d: %s' % (self.line, e), name)
        if self.blocks:
            raise Error('line %d: %s is never closed' % (self.blocks[-1]['line'], self.blocks[-1]['kind']), name)
        if self.bare and name and not disk:
            return
        self.end_proc()
        if disk:
            self.emit('QUIT')                           # (never reached: evict() in the runtime wants 2 bytes that are no text)

    def begin_proc(self, name):
        self.proc = name
        self.locals, self.statics, self.declared, self.used = {}, {}, set(), set()
        self.n_locals = self.n_params = 0

    def end_proc(self):
        self.lines.append((len(self.code), self.line))
        self.emit('RETN')
        self.frames[self.procs[self.proc]] = (self.n_locals, self.n_params)

    def warnings(self):
        return ['%sline %d: %s changes %s, which it has not declared' % (file and file.lower() + '.prg, ', line, proc, name)
                for (proc, name), (file, line) in self.loose.items() if name not in self.publics]

    def statement(self):
        kind, v = self.peek()
        if (kind, v) in (('op', '?'), ('op', '??')):
            self.i += 1
            if v == '?':
                self.emit('NL')
            else:
                self.emit('ROUTE', 0)
            if self.peek()[0] != 'end':
                self.expr()
                self.emit('PRINT')
                while self.is_op(','):
                    self.i += 1
                    self.emit('SPC')
                    self.expr()
                    self.emit('PRINT')
            return self.end_of_line()
        if (kind, v) == ('op', '@'):
            self.i += 1
            self.do_at()
            return self.end_of_line()
        if (kind, v) == ('op', '&'):                    # &name = value
            t = self.target()
            if not self.is_op('=') and not self.is_op(':='):
                raise Error('& can only be used for a name')
            self.i += 1
            self.expr()
            self.store_target(t)
            return self.end_of_line()
        if kind != 'name':
            raise Error('a statement cannot start with ' + v)
        memvar = self.memvar()                          # M->name = value: never a LOCAL
        v = self.peek()[1]
        if self.peek(1) in (('op', '='), ('op', ':=')):
            self.i += 2
            if memvar:
                self.expr()
                self.assigned(v)
                self.emit('STORE', self.name_no(v))
            else:
                self.assign(v)
            return self.end_of_line()
        if self.peek(1) == ('op', '['):                 # an element = value
            self.i += 1
            self.element(v, memvar)
            if not self.is_op('=') and not self.is_op(':='):
                raise Error('= expected')
            self.i += 1
            self.expr()
            self.emit('ESTORE')
            return self.end_of_line()
        if memvar:
            raise Error('= expected')
        # NAME(...) alone calls a function; but IF (a = b) and USE (name) are statements
        if self.peek(1) == ('op', '(') and (v[:10] in self.own or not any(self.word(k) for k in KEYWORDS)):
            self.i += 2
            self.call(v)
            self.emit('POP')
            return self.end_of_line()
        k = v if v in KEYWORDS else next((k for k in KEYWORDS if self.word(k)), None)
        if not k:
            raise Error('unknown statement ' + v)
        self.i += 1
        if k in LATER:
            raise Error(k + ' is not there yet')
        getattr(self, 'do_' + k.lower())()
        self.end_of_line()

    def assign(self, name):
        """X = X + number is so common that it has an instruction"""
        t = self.toks[self.i:]
        if (len(t) == 3 and t[0] == ('name', name) and t[1] == ('op', '+') and t[2][0] == 'num'
                and '.' not in t[2][1] and int(t[2][1]) < 256):
            self.assigned(name)
            self.add(self.var(name), int(t[2][1]))
            self.i += 3
            return
        self.expr()
        self.assigned(name)
        self.store(self.var(name))

    def do_store(self):
        self.expr()
        if not self.word('TO'):
            raise Error('TO expected')
        self.i += 1
        names = [self.target()]
        while self.is_op(','):
            self.i += 1
            names.append(self.target())
        for n in names[:-1]:
            self.emit('DUP')
            self.store_target(n)
        self.store_target(names[-1])

    def declare(self, one):
        """name [:= value], ...: one(name, has) for each; has: a value follows, for the caller to compile.
        name[n], ...: one(name, 'array'), which first calls size()"""
        while True:
            name = self.take_name()[:10]
            if self.is_op('['):
                one(name, 'array')
                if not self.is_op(','):
                    return
                self.i += 1
                continue
            if self.arrays_only:
                raise Error('[ expected')
            has = self.is_op(':=')
            self.i += has
            one(name, has)
            if not self.is_op(','):
                return
            self.i += 1

    def size(self):
        self.expect('[')
        self.expr()
        self.expect(']')

    def do_declare(self):
        self.arrays_only = True
        self.do_private()
        self.arrays_only = False

    def do_private(self, op='PRIVATE'):
        def one(name, has):
            if name in self.locals or name in self.statics:
                raise Error('%s is LOCAL or STATIC already' % name)
            if has == 'array':
                self.size()
                if op == 'PUBLIC':
                    self.emit('PUBLIC', self.name_no(name))
                self.emit('DIM', self.name_no(name), op == 'PUBLIC')
                self.declared.add(name)
                if op == 'PUBLIC':
                    self.publics.add(name)
                return
            if has:                                     # (first the value: it can use the one that gets hidden)
                self.expr()
            self.emit(op, self.name_no(name))
            if op == 'PUBLIC' and name == 'CLIPPER' and not has:
                self.emit('TRUE')                       # so a program for dBASE too can see what it runs in
                has = True
            if has:
                self.emit('STORE', self.name_no(name))
            self.declared.add(name)
            if op == 'PUBLIC':
                self.publics.add(name)
        self.declare(one)

    def do_public(self):
        self.do_private('PUBLIC')

    def new_name(self, name):
        if name in self.locals or name in self.statics or name in self.declared:
            raise Error('%s is declared already' % name)
        if name in self.used:
            raise Error('%s is used before it is declared' % name)

    def do_local(self):
        def one(name, has):
            self.new_name(name)
            if has == 'array':
                self.size()
                return self.emit('DIM', self.new_local(name) - 256, 2)
            if has:
                self.expr()
            v = self.new_local(name)
            if has:
                self.store(v)
        self.declare(one)

    def do_static(self):
        """A variable that stays. It is a PUBLIC one with a name nobody else can use"""
        def one(name, has):
            self.new_name(name)
            self.n_statics += 1
            v = self.name_no('#%d' % self.n_statics)
            self.emit('ONCE', v, 0, 0)                  # make it, or go on behind the value
            at = len(self.code) - 2
            if has == 'array':
                self.size()
                self.emit('DIM', v, 1)
            elif has:
                self.expr()
                self.emit('STORE', v)
            self.patch(at)
            self.statics[name] = '#%d' % self.n_statics
        self.declare(one)

    def do_parameters(self):
        names = [self.take_name()[:10]]
        while self.is_op(','):
            self.i += 1
            names.append(self.take_name()[:10])
        if self.n_params:
            raise Error('the parameters are behind the name already')
        for n in names:
            self.new_name(n)
        self.declared.update(names)
        self.emit('PARAMS', len(names), *[self.name_no(n) for n in names])

    # Blocks. 'next': the jump to the next ELSE or CASE; 'out': jumps behind the end

    def open(self, kind, **more):
        self.blocks.append(dict(kind=kind, line=self.line, out=[], next=None, **more))

    def block(self, kind, word):
        if not self.blocks or self.blocks[-1]['kind'] != kind:
            raise Error('%s without %s' % (word, kind) if not self.blocks else
                        '%s, but the %s of line %d is still open' % (word, self.blocks[-1]['kind'], self.blocks[-1]['line']))
        return self.blocks[-1]

    def close(self, b):
        if b['next']:
            self.patch(b['next'])
        for at in b['out']:
            self.patch(at)
        self.blocks.pop()

    def do_if(self):
        self.expr()
        self.open('IF', last=False)
        self.blocks[-1]['next'] = self.emit_jump('JF')

    def branch(self, b, word):
        if b['last']:
            raise Error(word + ' after ' + ('ELSE' if b['kind'] == 'IF' else 'OTHERWISE'))
        b['out'].append(self.emit_jump('JMP'))
        self.patch(b['next'])
        b['next'] = None

    def do_elseif(self):
        b = self.block('IF', 'ELSEIF')
        self.branch(b, 'ELSEIF')
        self.expr()
        b['next'] = self.emit_jump('JF')

    def do_else(self):
        b = self.block('IF', 'ELSE')
        self.branch(b, 'ELSE')
        b['last'] = True

    # (Clipper takes no notice of what is behind ENDIF, ENDCASE and ENDDO)
    def do_endif(self):
        self.close(self.block('IF', 'ENDIF'))
        self.i = len(self.toks)

    def do_do(self):
        if self.word('CASE') and self.peek(1)[0] == 'end':
            self.i += 1
            self.open('DO CASE', last=False)
        elif self.word('WHILE'):
            self.i += 1
            top = len(self.code)
            self.expr()
            self.open('DO WHILE', top=top)
            self.blocks[-1]['out'].append(self.emit_jump('JF'))
        else:
            name, n = self.take_name(), 0
            if self.peek()[0] != 'end':
                if not self.word('WITH'):
                    raise Error('WITH expected')
                self.i += 1

                def line_end():
                    return self.peek()[0] == 'end'
                n = self.arguments(line_end)
                if not n:
                    raise Error('a value is expected after WITH')
            self.emit('DO', self.proc_no(name), n)

    def do_case(self):
        b = self.block('DO CASE', 'CASE')
        if b['next']:
            self.branch(b, 'CASE')
        elif b['last']:
            raise Error('CASE after OTHERWISE')
        self.expr()
        b['next'] = self.emit_jump('JF')

    def do_otherwise(self):
        b = self.block('DO CASE', 'OTHERWISE')
        if b['next']:
            self.branch(b, 'OTHERWISE')
        b['last'] = True

    def do_endcase(self):
        self.close(self.block('DO CASE', 'ENDCASE'))
        self.i = len(self.toks)

    def do_enddo(self):
        b = self.block('DO WHILE', 'ENDDO')
        self.emit_jump('JMP', b['top'])
        self.close(b)
        self.i = len(self.toks)

    def do_for(self):
        name = self.take_name()
        if not self.is_op('=', ':='):
            raise Error('= expected')
        self.i += 1
        self.expr()
        self.assigned(name)
        no = self.var(name)
        self.store(no)
        if not self.word('TO'):
            raise Error('TO expected')
        self.i += 1
        # The limit and the step are calculated again every time, as in Clipper. The step is
        # needed at the top and at NEXT: remember where it is in the line.
        top = len(self.code)
        self.counter(no)
        self.expr()
        step = None
        if self.word('STEP'):
            self.i += 1
            step = self.toks[self.i:]
            self.expr()
        sign = 1 if not step else -1 if step[0] == ('op', '-') else 1
        if not step:
            self.emit('LE')
            self.open('FOR', top=top, name=no, step=None, again=[])
            self.blocks[-1]['out'].append(self.emit_jump('JF'))
        else:
            self.open('FOR', top=top, name=no, step=step, again=[])
            self.blocks[-1]['out'].append(self.emit_jump('FORTEST'))

    def counter(self, no):
        """The counter of a FOR is the variable, also if there is a field with that name (else the loop would never end). OPT is slower than VAR: so
        only in a program that opens tables, for a counter that is no LOCAL"""
        self.loose_counters |= no < 256
        self.emit('OPT', no) if self.careful and no < 256 else self.load(no)

    def do_next(self):
        b = self.block('FOR', 'NEXT')
        if self.peek()[0] == 'name':
            if self.var(self.take_name()) != b['name']:
                raise Error('NEXT for another FOR')
        for at in b['again']:
            self.patch(at)
        if not b['step'] and (b['name'] > 255 or not self.careful):
            self.add(b['name'], 1)
        else:
            rest = self.toks, self.i
            self.toks, self.i = b['step'] or [('num', '1')], 0
            self.counter(b['name'])
            self.expr()
            self.emit('ADD')
            self.store(b['name'])
            self.toks, self.i = rest
        self.emit_jump('JMP', b['top'])
        self.close(b)

    def loop_block(self, word):
        for b in reversed(self.blocks):
            if b['kind'] in ('DO WHILE', 'FOR'):
                return b
            if b['kind'] == 'BEGIN SEQUENCE' and not b['recover']:
                raise Error(word + ' cannot leave BEGIN SEQUENCE: put it behind END')
        raise Error(word + ' outside a loop')

    def do_loop(self):
        b = self.loop_block('LOOP')
        if b['kind'] == 'FOR':
            b['again'].append(self.emit_jump('JMP'))
        else:
            self.emit_jump('JMP', b['top'])

    def do_exit(self):
        self.loop_block('EXIT')['out'].append(self.emit_jump('JMP'))

    def do_begin(self):
        """BEGIN SEQUENCE ... [RECOVER ...] END: an error, or BREAK, goes on at RECOVER or behind END"""
        if not self.words('SEQUENCE'):
            raise Error('SEQUENCE expected')
        depth = sum(b['kind'] == 'BEGIN SEQUENCE' for b in self.blocks)
        n = self.hidden(90 + depth)
        self.emit('SEQ', n - 256, 0, 0)
        self.open('BEGIN SEQUENCE', recover=False)
        self.blocks[-1]['next'] = len(self.code) - 2

    def do_recover(self):
        b = self.block('BEGIN SEQUENCE', 'RECOVER')
        if b['recover']:
            raise Error('RECOVER twice')
        b['recover'] = True
        self.emit('SEQEND')
        b['out'].append(self.emit_jump('JMP'))
        self.patch(b['next'])
        b['next'] = None
        self.record_again()

    def record_again(self):
        """After an error in APPEND FROM name SDF a line of that file is in the memory of the record. So read the record again"""
        self.sequences = True
        if self.reread:
            self.emit('FUNC', FUNCTION_NO['FCOUNT'], 0)     # (is there a table?)
            self.emit('INT', 0)
            self.emit('GT')
            out = self.emit_jump('JF')
            self.emit('FUNC', FUNCTION_NO['RECNO'], 0)
            self.emit('GO')
            self.patch(out)

    def do_end(self):
        """END is good for every block but FOR"""
        kind = self.blocks[-1]['kind'] if self.blocks else ''
        if not self.words('SEQUENCE') and kind in ('IF', 'DO CASE', 'DO WHILE'):
            return {'IF': self.do_endif, 'DO CASE': self.do_endcase, 'DO WHILE': self.do_enddo}[kind]()
        b = self.block('BEGIN SEQUENCE', 'END')
        if not b['recover']:
            self.emit('SEQEND')
        self.close(b)
        if not b['recover']:
            self.record_again()

    def do_endsequence(self):
        self.do_end()

    def do_break(self):
        self.emit('BREAK')

    def do_procedure(self, function=False):
        if self.blocks:
            raise Error('the %s of line %d is still open' % (self.blocks[-1]['kind'], self.blocks[-1]['line']))
        name = self.take_name()[:10]
        if not self.proc and len(self.code) == self.head_end and 'MAIN' in self.own:
            self.emit('DO', self.proc_no('MAIN'), 0)    # nothing before the first procedure: begin with Main()
        if self.bare and self.files[-1]['name']:        # nothing before it: the file has no code without a name
            if self.files[-1]['disk']:
                del self.starts[self.procs[self.proc]]
        else:
            self.end_proc()
        self.bare = None
        n = self.proc_no(name)
        if n in self.starts:
            raise Error('there is a %s already' % name)
        self.starts[n] = len(self.code)
        self.in_function = function
        self.begin_proc(name)
        if self.is_op('('):                             # FUNCTION name(a, b), as in Clipper 5: LOCALs
            self.i += 1
            while not self.is_op(')'):
                p = self.take_name()[:10]
                self.new_name(p)
                self.new_local(p)
                if not self.is_op(')'):
                    self.expect(',')
            self.i += 1
            self.n_params = self.n_locals

    def do_function(self):
        self.do_procedure(True)

    def do_return(self):
        if self.peek()[0] == 'end':
            self.emit('RETN')
        else:
            self.expr()
            self.emit('RET')

    def text(self, s):
        self.emit('TEXT', len(s), *s.encode('cp437'))

    def do_run(self):
        """RUN name, (value) or &name [WITH text]: the name of the file and a 0, and the text"""
        if self.peek()[0] == 'name':
            name = self.take_name()
            if self.is_op('.'):                         # RUN guess.prg
                self.i += 2
            if len(name) > 13:
                raise Error('the name of a program has at most 13 characters')
            self.text(name + '.KR\0')
        else:
            self.file('WITH')
            self.emit('FUNC', FUNCTION_NO['TRIM'], 1)
            self.emit('FUNC', FUNCTION_NO['UPPER'], 1)
            self.store(self.hidden(98))
            self.text('.')                              # with an ending it is the name of a file, as ADIR() gives it
            self.load(self.hidden(98))
            self.emit('IN')
            no = self.emit_jump('JF')
            self.load(self.hidden(98))
            self.text('\0')
            out = self.emit_jump('JMP')
            self.patch(no)
            self.load(self.hidden(98))
            self.text('.KR\0')
            self.patch(out)
            self.emit('ADD')
        if self.words('WITH'):
            self.expr()
            self.text('')                               # (a number is a wrong type)
            self.emit('ADD')
        else:
            self.text('')
        self.emit('RUN')

    def do_quit(self):
        self.emit('QUIT')

    # ---- The screen ----

    def words(self, *ws):
        """Is this keyword next? Then go on behind it"""
        if any(self.word(w) for w in ws):
            self.i += 1
            return True
        return False

    def do_at(self):
        def corner():
            self.expr()
            self.expect(',')
            self.expr()
        start = self.i
        corner()
        if self.peek()[0] == 'end':                     # @ r, c: the rest of the line is made empty, and the cursor is there
            self.i = start
            self.expr()
            self.number('79')
            self.emit('CLEARBOX')
            self.i = start
            corner()
            return self.emit('AT')
        if self.is_op(','):
            self.i += 1
            corner()
            if not self.words('BOX'):
                raise Error('BOX expected')
            if self.peek()[0] == 'text' and self.peek()[1] in BOXES and self.peek(1)[0] == 'end':
                return self.emit('BOX', BOXES[self.take()[1]])
            self.expr()
            self.library('_BOX', 5)
            return self.emit('POP')
        if self.words('TO'):
            corner()
            self.emit('BOX', 2 if self.words('INVERT') else self.words('DOUBLE'))
            return
        if self.words('CLEAR'):
            if self.words('TO'):
                corner()
            else:                                       # to the bottom right corner
                self.number('24')
                self.number('79')
            self.emit('CLEARBOX')
            return
        if self.messages and self.words('PROMPT'):      # the menu of compiler/library
            self.expr()
            self.expr() if self.words('MESSAGE') else self.text('')
            self.library('_MENU', 4)
            return self.emit('POP')
        self.emit('SAYAT' if self.word('SAY') else 'AT')
        if self.words('PROMPT'):
            self.expr()
            self.emit('PROMPT')
            return
        said = self.words('SAY')
        if said:
            self.expr()
            if self.words('PICTURE'):
                self.expr()
                self.emit('FUNC', FUNCTION_NO['TRANSFORM'], 2)
            self.emit('PRINT')
        if self.words('GET'):
            if said:
                self.emit('SPC')
            if self.is_op('&'):
                self.i += 1
                return self.get(None, self.macro)
            memvar = self.memvar()
            name = self.take_name()
            if self.is_op('['):
                self.element(name, memvar)
                self.emit('EREF')
                self.get(None)
            else:
                self.get(name, None, memvar)
        elif not said:
            raise Error('SAY, GET, TO, CLEAR or PROMPT expected')

    def memvar(self):
        """Is it M->name? Then go on at the name"""
        if self.peek() in (('name', 'M'), ('name', 'MEMVAR')) and self.peek(1) == ('op', '->'):
            self.i += 2
            return True
        return False

    def get(self, name, macro=None, memvar=False):
        """What follows GET name. RANGE and VALID stand here in the p-code, but only READ calculates
        them, so there is a jump over them. The picture must be the last thing on the stack."""
        v = 0                                           # (None: an element, whose cell is on the stack; or a macro)
        if macro:
            macro_at = self.i
            self.skip_macro()
        if name:
            self.assigned(name)
            v = self.name_no(name) if memvar else self.var(name)
        picture = valid = rng = None
        while self.peek()[0] != 'end':
            if self.words('PICTURE'):
                picture = self.i
                self.skip_expr()
            elif self.words('RANGE'):
                rng = self.i
                if not self.is_op(','):
                    self.skip_expr()
                self.expect(',')
                if self.peek()[0] != 'end' and not self.word('VALID') and not self.word('PICTURE'):
                    self.skip_expr()
            elif self.words('VALID'):
                valid = self.i
                self.skip_expr()
            else:
                return self.end_of_line()
        start, uses = 0, self.local_uses
        if rng is not None or valid is not None:
            over = self.emit_jump('JMP')
            start = len(self.code)
            if rng is not None:
                self.i = rng
                self.emit('OPT', v) if memvar else self.load(v) if name else self.emit('GETVAL')
                for last in (False, True):
                    if self.is_op(',') or self.peek()[0] == 'end' or self.word('VALID') or self.word('PICTURE'):
                        self.emit('TRUE')               # no limit
                    else:
                        self.expr()
                    if not last:
                        self.expect(',')
                self.emit('FUNC', FUNCTION_NO['(RANGE)'], 3)
            if valid is not None:
                if rng is not None:
                    both = self.emit_jump('AND')
                self.i = valid
                self.expr()
                if rng is not None:
                    self.patch(both)
            self.emit('RET')
            self.patch(over)
        uses = self.local_uses > uses
        if picture is not None:
            self.i = picture
            self.expr()
        if macro:
            self.i = macro_at
            macro()
            v = 255
        self.i = len(self.toks)
        self.emit('GET', v & 255, *start.to_bytes(2, 'little'), (picture is not None) + 2 * (v > 255 or memvar) + 4 * uses + 8 * (memvar or (name is None and not macro)) + 16 * (v > 255 and self.readvar))
        if v > 255:                                     # (READVAR() must know the name; nobody else does)
            if self.readvar:
                self.code.append(self.name_no(name))
            self.nameless |= not self.readvar

    def skip_expr(self):
        """Go over an expression, to come back to it"""
        keep = len(self.code)
        names, procs = dict(self.names), dict(self.procs)
        functions = set(self.functions)
        self.expr()
        del self.code[keep:]
        self.names, self.procs, self.functions = names, procs, functions

    def do_read(self):
        self.emit('READ')

    def do_clear(self):
        if self.words('TYPEAHEAD'):
            self.emit('TEXT', 0)
            return self.emit('KEYBOARD')
        if self.words('GETS'):
            return self.emit('SETTING', 9, 0)
        self.words('SCREEN')
        self.emit('CLS')

    def do_menu(self):
        if not self.words('TO'):
            raise Error('TO expected')
        if self.peek(1) == ('op', '['):
            raise Error('MENU TO needs a variable, not an element')
        name = self.take_name()
        self.assigned(name)
        v = self.var(name)
        self.load(v) if v > 255 else self.emit('OPT', v)
        self.library('_MENU', 1) if self.messages else self.emit('MENU')
        self.store(v)

    def do_wait(self):
        self.emit('ROUTE', 1)
        if self.peek()[0] != 'end' and not self.word('TO'):
            self.expr()
        else:
            data = b'Press any key to continue...'
            self.emit('TEXT', len(data), *data)
        self.emit('PRINT')
        self.emit('WAIT')
        if self.words('TO'):
            t = self.target()
            self.emit('FUNC', FUNCTION_NO['LASTKEY'], 0)
            self.emit('FUNC', FUNCTION_NO['CHR'], 1)
            self.store_target(t)

    def do_accept(self):
        """ACCEPT [text] TO name: a GET up to the end of the line, and its READ"""
        self.emit('NL')
        if not self.word('TO'):
            self.expr()
            self.emit('PRINT')
        if not self.words('TO'):
            raise Error('TO expected')
        self.emit('ROUTE', 1)
        name = self.take_name()
        self.assigned(name)
        v = self.var(name)
        self.emit('INT', 79)
        self.emit('FUNC', FUNCTION_NO['COL'], 0)
        self.emit('SUB')
        self.emit('FUNC', FUNCTION_NO['SPACE'], 1)
        self.store(v)
        self.get(name, None, v < 256)                   # (the variable, also if there is a field with that name)
        self.emit('READ')
        self.load(v) if v > 255 else self.emit('OPT', v)
        self.emit('FUNC', FUNCTION_NO['TRIM'], 1)
        self.store(v)

    def do_text(self):
        """(The lines of TEXT ... ENDTEXT don't come here: see compile_file())"""
        if self.words('TO'):
            raise Error('TEXT TO is not there yet: use SET PRINT ON')
        raise Error('ENDTEXT is missing')

    def do_keyboard(self):
        self.expr()
        self.emit('KEYBOARD')

    # ---- Tables ----

    def file(self, *ends):
        """A file name: without quotes, up to the end of the line or one of these words, or an
        expression in ( )"""
        if self.is_op('('):
            self.expr()
            return
        name, pieces = '', 0

        def literal():
            nonlocal name, pieces
            data = name.encode('cp437', 'replace')
            self.emit('TEXT', len(data), *data)
            if pieces:
                self.emit('ADD')
            name, pieces = '', pieces + 1
        while self.peek()[0] != 'end' and not ((name or pieces) and any(self.peek()[1] == w for w in ends)):
            if self.is_op('&'):                         # USE &file is USE (file), and USE cust&year is USE ("cust" + year)
                if name:
                    literal()
                self.i += 1
                self.macro_text()
                if self.is_op('[', '->'):
                    raise Error('& works with a name only, not with a part of one')
                if pieces:
                    self.emit('ADD')
                pieces += 1
            else:
                name += self.take()[1]
        if pieces:
            if name:
                literal()
            return
        if not name:
            raise Error('a file name is expected')
        whole = name
        literal()
        return whole.split('.')[0]

    def area(self):
        """The number of an area on the stack: an alias, a letter, or a number"""
        if self.is_op('&'):
            self.i += 1
            self.macro()
            self.emit('AREA', 255)
        elif self.peek()[0] == 'name':
            name = self.take_name()
            if name in tuple('ABCDEF'):
                self.emit('INT', 'ABCDEF'.index(name) + 1)
            else:
                self.emit('AREA', self.alias(name))
        else:
            self.expr()

    def do_select(self):
        self.area()
        self.emit('SELECT')

    def do_use(self):
        if self.peek()[0] == 'end':
            return self.emit('CLOSE')
        self.uses += 1
        alias = self.file('INDEX', 'ALIAS', 'EXCLUSIVE')
        self.emit('USE')
        k = self.i                                      # (ALIAS can come before or behind INDEX)
        while self.peek()[0] != 'end' and not self.word('ALIAS'):
            self.i += 1
        if self.words('ALIAS'):
            alias = self.take_name()
            del self.toks[self.i - 2:self.i]
        self.i = k
        if alias and re.match(r'[A-Z]\w*$', alias):
            self.emit('ALIAS', self.alias(alias))
        self.words('EXCLUSIVE')
        if self.words('INDEX'):
            self.file(',')
            self.one_index()
            self.emit('SETINDEX')

    def one_index(self):
        if self.is_op(','):
            raise Error('only one index at a time works so far')

    def do_index(self):
        if not self.words('ON'):
            raise Error('ON expected')
        def field():
            if self.is_op('&'):
                self.i += 1
                self.macro()
                return 255
            return self.name_no(self.take_name())
        if self.is_op('&'):
            self.i += 1
            return self.index_on_text()
        how, start = 0, len(self.code)
        name = self.take_name()
        if name in ('UPPER', 'DTOS') and self.is_op('('):
            how = 1 if name == 'UPPER' else 2
            self.i += 1
            no = field()
            self.expect(')')
        else:
            no = self.name_no(name)
        macro = bytes(self.code[start:])                # (it must come behind the name of the file)
        del self.code[start:]
        if not self.words('TO'):
            raise Error('only INDEX ON a field, UPPER(field) or DTOS(field) works so far')
        self.file()
        self.code += macro
        self.emit('INDEX', no, how)

    def index_on_text(self):
        """INDEX ON &key: the text can be the name of a field, or UPPER(field) or DTOS(field)"""
        key = self.hidden(97)
        self.macro_text()
        for f in 'TRIM', 'LTRIM', 'UPPER':
            self.emit('FUNC', FUNCTION_NO[f], 1)
        self.store(key)
        if not self.words('TO'):
            raise Error('TO expected')
        at, out = self.i, []
        for how, begin in (1, 'UPPER('), (2, 'DTOS('), (0, ''):
            if begin:                                   # IF SUBSTR(key, 1, 6) == "UPPER(" .AND. SUBSTR(key, -1) == ")"
                self.load(key)
                self.emit('INT', 1)
                self.emit('INT', len(begin))
                self.emit('FUNC', FUNCTION_NO['SUBSTR'], 3)
                self.text(begin)
                self.emit('SAME')
                both = self.emit_jump('AND')
                self.load(key)
                self.number('1')
                self.emit('NEG')
                self.emit('FUNC', FUNCTION_NO['SUBSTR'], 2)
                self.text(')')
                self.emit('SAME')
                self.patch(both)
                other = self.emit_jump('JF')
            self.i = at
            self.file()
            self.load(key)
            if begin:                                   # SUBSTR(key, 7, LEN(key) - 7), without blanks in front
                self.emit('INT', len(begin) + 1)
                self.load(key)
                self.emit('FUNC', FUNCTION_NO['LEN'], 1)
                self.emit('INT', len(begin) + 1)
                self.emit('SUB')
                self.emit('FUNC', FUNCTION_NO['SUBSTR'], 3)
                self.emit('FUNC', FUNCTION_NO['LTRIM'], 1)
            self.emit('MACRO')
            self.emit('INDEX', 255, how)
            if begin:
                out.append(self.emit_jump('JMP'))
                self.patch(other)
        for at in out:
            self.patch(at)

    def do_seek(self):
        self.expr()
        self.emit('SEEK')

    def do_reindex(self):
        self.emit('REINDEX')

    def do_set(self):
        if self.words('INDEX'):
            if not self.words('TO'):
                raise Error('TO expected')
            if self.peek()[0] == 'end':
                return self.emit('NOINDEX')
            self.file(',')
            self.one_index()
            self.emit('SETINDEX')
        elif self.words('ORDER'):
            if not self.words('TO'):
                raise Error('TO expected')
            self.expr()
            self.emit('ORDER')
        elif self.words('FILTER'):
            if not self.words('TO'):
                raise Error('TO expected')
            if self.peek()[0] == 'end':
                return self.emit('FILTER', 0, 0)
            start = self.i
            if self.is_op('&'):
                self.i += 1
                self.skip_expr() if self.is_op('(') else self.skip_macro()
                whole, self.i = self.peek()[0] == 'end', start
                if whole:
                    return self.filter_text()
            self.outside = 'SET FILTER'
            at = self.aside(self.expr)
            self.outside = ''
            self.emit('FILTER', *at.to_bytes(2, 'little'))
        elif self.words('KEY'):
            self.expr()
            if not self.words('TO'):
                raise Error('TO expected')
            if self.peek()[0] == 'end':
                return self.emit('SETKEY', 0, 0)
            self.set_key(self.take_name())
        elif self.words('MESSAGE'):
            if not self.words('TO'):
                raise Error('TO expected')
            if self.peek()[0] == 'end':
                self.emit('INT', 0)
            else:
                self.expr()
            self.emit('TRUE' if self.words('CENTER', 'CENTRE') else 'FALSE')
            self.library('_MENU', 2)
            self.emit('POP')
        elif self.words('TYPEAHEAD'):                   # (the C64 always has room for 10 keys, and KEYBOARD for 80)
            if not self.words('TO'):
                raise Error('TO expected')
            self.skip_expr()
        elif self.peek()[1] in NO_CODE:
            name, how = self.take_name(), self.take_name()
            if how not in ('ON', 'OFF'):
                raise Error('ON or OFF expected')
            if how not in NO_CODE[name].split():
                raise Error('SET %s %s is not there' % (name, how) + (': ' + WHY_NOT[name] if name in WHY_NOT else ' yet'))
        elif self.words('RELATION'):
            if self.words('ADDITIVE'):                  # (before TO, or at the end)
                pass
            elif self.toks[-1] == ('name', 'ADDITIVE'):
                self.toks.pop()
            else:
                self.emit('RELATION', 0, 0)
            if not self.words('TO'):
                raise Error('TO expected')
            while self.peek()[0] != 'end':
                self.outside = 'SET RELATION'
                at = self.aside(self.expr)
                self.outside = ''
                if not self.words('INTO'):
                    raise Error('INTO expected')
                self.area()
                self.emit('RELATION', *at.to_bytes(2, 'little'))
                if not self.is_op(','):
                    break
                self.i += 1
        elif self.words('CURSOR'):
            on = self.word('ON')
            if not self.words('ON', 'OFF'):
                raise Error('ON or OFF expected')
            self.emit('SETTING', 4, not on)
        elif self.words('PROCEDURE'):
            if not self.words('TO'):
                raise Error('TO expected')
            if self.peek()[0] != 'end':
                name = self.take_name()[:10]
                text = self.find(name)
                if text is None:
                    raise Error('no file %s.prg' % name.lower())
                if name not in [n for n, _ in self.memory_files]:
                    self.memory_files.append((name, text))
                    self.own |= self.defined(text)
        elif self.words('DEVICE'):
            to = self.words('TO')
            printer = self.word('PRINT')
            if not to or not self.words('PRINT', 'SCREEN'):
                raise Error('SET DEVICE TO PRINT or SCREEN expected')
            self.emit('PRINTER', 12 if printer else 4)
        elif self.word('PRINT') or self.word('CONSOLE'):
            printer = self.word('PRINT')
            self.i += 1
            on = self.word('ON')
            if not self.words('ON', 'OFF'):
                raise Error('ON or OFF expected')
            self.emit('PRINTER', (10 if on else 2) if printer else (1 if on else 9))
        elif self.words('PRINTER'):
            if not self.words('TO'):
                raise Error('TO expected')
            port = self.peek()[1]
            if self.peek()[0] == 'end' or (port in ('PRN', 'LPT1', 'LPT2') and self.peek(1)[0] == 'end'):
                self.i = len(self.toks)
                self.emit('PRINTER', 133 if port == 'LPT2' else 132)
            else:
                self.file()
                self.emit('PRINTER', 131)
        elif self.words('COLOR'):
            self.colour()
        elif self.words('DATE'):
            order = {'BRITISH': 0, 'FRENCH': 0, 'AMERICAN': 1, 'ANSI': 2}
            name = self.take_name()
            if name not in order:
                raise Error('SET DATE BRITISH, FRENCH, AMERICAN or ANSI expected')
            self.emit('SETTING', 3, order[name])
        elif self.peek()[1] in ('SOFTSEEK', 'DELETED', 'EXACT') or self.word('DELETED') or self.word('SOFTSEEK'):
            which = 0 if self.word('SOFTSEEK') else 1 if self.word('DELETED') else 2
            self.i += 1
            on = self.word('ON')
            if not self.words('ON', 'OFF'):
                raise Error('ON or OFF expected')
            self.emit('SETTING', which, on)
        else:
            raise Error('SET %s is not there yet' % self.peek()[1])

    def filter_text(self):
        """SET FILTER TO &name: the text is kept for this table (in _EVAL()), because the filter works on when the variable is gone or changed"""
        start = self.i + 1

        def text():
            self.i = start
            self.expr() if self.is_op('(') else self.macro_text()
        text()
        self.emit('FUNC', FUNCTION_NO['EMPTY'], 1)
        some = self.emit_jump('JF')
        self.emit('FILTER', 0, 0)
        out = self.emit_jump('JMP')
        self.patch(some)
        text()
        self.emit('INT', 1)
        self.library('_EVAL', 2)
        self.emit('POP')
        at = self.aside(lambda: self.evaluate(0))
        self.emit('FILTER', *at.to_bytes(2, 'little'))
        self.patch(out)

    def do_eject(self):
        self.emit('PRINTER', 130)

    def do_close(self):
        if self.words('INDEX'):
            return self.emit('NOINDEX')
        self.words('ALL', 'DATABASES')
        self.emit('CLOSEALL')

    def do_go(self):
        if self.words('TOP'):
            self.emit('TOP')
        elif self.words('BOTTOM'):
            self.emit('BOTTOM')
        else:
            self.expr()
            self.emit('GO')

    do_goto = do_go

    def do_skip(self):
        if self.peek()[0] == 'end':
            self.number('1')
        else:
            self.expr()
        self.emit('SKIP')

    def do_append(self):
        if self.words('FROM'):
            return self.append_from()
        if not self.words('BLANK'):
            raise Error('APPEND BLANK or APPEND FROM expected')
        self.emit('APPEND')

    # ---- Files: KETCH.FILES ----

    def file_op(self, what):
        self.emit('FILES', FILES[what][1], FILES[what][0])

    def do_create(self):
        """CREATE TABLE name (field type(length, decimals), ...); CREATE name FROM table; CREATE name: an empty one for that"""
        self.uses += 1
        fields = []
        if self.word('TABLE') and self.peek(1)[0] != 'end' and self.peek(1) != ('op', '.') and not self.word('FROM', 1):
            self.i += 1
            name = self.i
            self.file('(')
            self.expect('(')
            while True:
                fields.append(self.new_field([f[0] for f in fields]))
                if not self.is_op(','):
                    break
                self.i += 1
            self.expect(')')
        else:
            at = name = self.i
            keep = len(self.code)
            self.file('FROM')
            if self.words('FROM'):
                del self.code[keep:]
                behind = self.i
                self.file()
                self.emit('USE')
                end = self.i
                self.i = at
                self.file('FROM')
                self.i = end
                self.file_op('NEW_FROM')
                self.i = at                             # and open it
                alias = self.file('FROM')
                self.i = end
                return self.use_new(alias)
            fields = [('FIELD_NAME', 'C', 10, 0), ('FIELD_TYPE', 'C', 1, 0), ('FIELD_LEN', 'N', 3, 0), ('FIELD_DEC', 'N', 3, 0)]
        if len(fields) > 32:
            raise Error('more than 32 fields')
        if sum(f[2] for f in fields) > 511:
            raise Error('a record can have 512 characters at most')
        for part in fields[:16], fields[16:]:           # (a text has room for 18)
            data = b''.join(f[0].encode() + b'\0' + f[1].encode() + bytes(f[2:]) for f in part)
            self.emit('TEXT', len(data), *data)
        self.file_op('NEW_FIELDS')
        end, self.i = self.i, name                      # and open it
        alias = self.file('(', 'FROM')
        self.i = end
        self.use_new(alias)

    def use_new(self, alias):
        self.emit('USE')
        if alias and re.match(r'[A-Z]\w*$', alias):
            self.emit('ALIAS', self.alias(alias))

    def new_field(self, there):
        name, kind = self.take_name(), self.take_name()
        if len(name) > 10 or not name[0].isalpha():
            raise Error('not a name for a field: ' + name)
        if name in there:
            raise Error('two fields with the name ' + name)
        size = []
        if self.is_op('(') or self.peek()[0] == 'num':
            bracket = self.is_op('(')
            self.i += bracket
            while self.peek()[0] == 'num' and self.peek()[1].isdigit():
                size.append(int(self.take()[1]))
                if bracket and self.is_op(','):
                    self.i += 1
            if bracket:
                self.expect(')')
        if kind in ('D', 'L') and not size:
            return name, kind, 8 if kind == 'D' else 1, 0
        if kind == 'C' and len(size) == 1 and 1 <= size[0] <= 254:
            return name, kind, size[0], 0
        if kind == 'N' and len(size) in (1, 2) and 1 <= size[0] <= 10 and (len(size) == 1 or not size[1] or size[1] + 2 <= size[0]):
            return name, kind, size[0], size[1] if len(size) > 1 else 0
        raise Error('field %s: C(1 to 254), N(1 to 10, decimals), D or L expected' % name)

    def again(self, body):
        """Do body() for the records of the scope, twice: before, they are counted. The number is in hidden(1) then"""
        back = any(w in self.scope for w in ('NEXT', 'REST', 'WHILE')) and 'ALL' not in self.scope
        if back:
            self.emit('FUNC', FUNCTION_NO['RECNO'], 0)
            self.store(self.hidden(2))
        self.emit('INT', 0)
        self.store(self.hidden(1))
        self.records(lambda: self.add(self.hidden(1), 1), True)
        self.emit('COMMIT')
        yield
        if back:
            self.load(self.hidden(2))
            self.emit('GO')
        self.records(body, True)
        yield

    def do_copy(self):
        if self.words('FILE'):
            self.file('TO')
            if not self.words('TO'):
                raise Error('TO expected')
            self.file()
            return self.file_op('FILE_COPY')
        what = ''
        if self.words('STRUCTURE'):
            what = 'NEW_LIST' if self.words('EXTENDED') else 'NEW_SAME'
        if not self.words('TO'):
            raise Error('TO expected')
        ends = ('FIELDS', 'STRUCTURE', 'SDF', 'DELIMITED', 'FOR', 'WHILE', 'ALL', 'REST', 'NEXT', 'RECORD')
        name = self.i
        kind = None if what else self.text_kind('COPY TO')
        keep = len(self.code)
        self.file(*ends)
        if not what and self.words('STRUCTURE'):
            what = 'NEW_LIST' if self.words('EXTENDED') else 'NEW_SAME'
        if what:
            self.emit('COMMIT')
            return self.file_op(what)
        del self.code[keep:]
        fields = []
        if self.words('FIELDS'):
            while True:
                fields.append(self.name_no(self.take_name()))
                if not self.is_op(','):
                    break
                self.i += 1
        self.find_scope()
        if not self.at_scope():
            self.end_of_line()
        if kind is not None:
            self.i = name
            self.text_copy(kind, fields)
            self.i = len(self.toks)
            return

        def again(what):                                # the name of the file once more
            self.i = name
            self.file(*ends)
            if what == 'COPY_BEGIN':
                self.load(self.hidden(1))
                self.emit('TEXT', len(fields), *fields)
            self.file_op(what)

        def one():
            self.emit('TEXT', len(fields), *fields)
            self.file_op('COPY_RECORD')
        steps = self.again(one)
        next(steps)
        again('COPY_BEGIN')
        next(steps)
        again('COPY_END')
        self.i = len(self.toks)

    # ---- Text files: SDF and DELIMITED (textfile.h) ----

    def text_kind(self, what):
        """SDF or DELIMITED [WITH ...] in this statement? Takes it out of it, and returns the character around texts ('' for SDF), or None"""
        for i in range(self.i + 1, len(self.toks)):
            if self.toks[i] in (('name', 'SDF'), ('name', 'DELIMITED')) and self.ends_value(self.toks[i - 1]):
                break
        else:
            return None
        n, kind = 1, '' if self.toks[i][1] == 'SDF' else '"'
        if kind and self.peek(i + 1 - self.i) == ('name', 'WITH'):
            t = self.peek(i + 2 - self.i)
            j = 0
            if t == ('op', '('):
                j, t = 2, self.peek(i + 3 - self.i)
                if self.peek(i + 4 - self.i) != ('op', ')'):
                    t = ('', '')
            n = 3 + j
            if t == ('name', 'BLANK') and not j:
                if what == 'COPY TO':
                    raise Error('DELIMITED WITH BLANK is for APPEND FROM only')
                kind = ' '
            elif t[0] == 'text' and len(t[1].encode('cp437', 'replace')) == 1 and t[1] not in ' ,':
                kind = t[1]
            else:
                raise Error('DELIMITED WITH wants one character between quotes, or BLANK')
        del self.toks[i:i + n]
        return kind

    def text_file(self, what, a=None, b=''):
        """Call _TEXTFILE(a, b, what); a: a function that puts it on the stack"""
        if a:
            a()
        else:
            self.text('')
        data = b.encode('cp437', 'replace')
        self.emit('TEXT', len(data), *data)
        self.emit('INT', TEXT_FILE.index(what))
        self.emit('FUNC', FUNCTION_NO['_TEXTFILE'], 3)
        self.textfile = True
        if what != 'GET':
            self.emit('POP')

    def text_copy(self, kind, fields):
        name = self.i

        def file():
            self.i = name
            self.file('FIELDS', 'FOR', 'WHILE', 'ALL', 'REST', 'NEXT', 'RECORD')
        self.emit('COMMIT')
        self.text_file('WRITE', file)
        self.records(lambda: self.text_file('PUT', lambda: self.emit('TEXT', len(fields), *fields), kind), True)
        self.text_file('ENDWRITE', file)

    def text_append(self, kind):
        """The lines are counted first, as in append_from(). Each line is in the memory of the selected table when FOR and WHILE look at it"""
        name = self.i
        self.appends_text = True

        def file():
            self.i = name
            self.file('FOR', 'WHILE', 'ALL', 'REST', 'NEXT', 'RECORD')
        keep = len(self.code)
        file()
        del self.code[keep:]
        self.find_scope()
        if not self.at_scope():
            self.end_of_line()
        if 'RECORD' in self.scope:
            raise Error('APPEND FROM a text file: RECORD is not possible')

        def lines(body):
            self.text_file('READ', file)
            if 'NEXT' in self.scope:
                self.part('NEXT')
                self.store(self.hidden(0))
            top, out = len(self.code), []
            if 'NEXT' in self.scope:
                self.load(self.hidden(0))
                self.emit('INT', 0)
                self.emit('GT')
                out.append(self.emit_jump('JF'))
                self.load(self.hidden(0))
                self.emit('INT', 1)
                self.emit('SUB')
                self.store(self.hidden(0))
            self.text_file('GET', None, kind)
            out.append(self.emit_jump('JF'))
            for w in 'WHILE', 'FOR':
                if w in self.scope:
                    self.part(w)
                    at = self.emit_jump('JF')
                    if w == 'WHILE':
                        out.append(at)
                    else:
                        self.code[at:at + 2] = top.to_bytes(2, 'little')
            body()
            self.emit_jump('JMP', top)
            for at in out:
                self.patch(at)
            self.text_file('END')
        self.emit('COMMIT')
        self.emit('INT', 0)
        self.store(self.hidden(1))
        lines(lambda: self.add(self.hidden(1), 1))
        self.load(self.hidden(1))
        self.file_op('APPEND_BEGIN')
        lines(lambda: self.text_file('KEEP'))
        self.file_op('APPEND_END')
        self.emit('PACK', 0)                            # (open the new file)
        self.i = len(self.toks)

    def append_from(self):
        """The records of the other table are written behind those of this one, in a new file"""
        kind = self.text_kind('APPEND FROM')
        if kind is not None:
            return self.text_append(kind)
        self.uses += 1
        self.emit('FUNC', FUNCTION_NO['SELECT'], 0)
        self.store(self.hidden(3))
        self.emit('INT', 0)
        self.emit('SELECT')
        self.file('FOR', 'WHILE', 'ALL', 'REST', 'NEXT', 'RECORD', 'SDF', 'DELIMITED')
        self.emit('USE')
        self.emit('FUNC', FUNCTION_NO['SELECT'], 0)
        self.store(self.hidden(4))
        self.find_scope()
        if not self.at_scope():
            self.end_of_line()

        def one():
            self.load(self.hidden(3))
            self.file_op('APPEND_RECORD')

        def select(n):
            self.load(self.hidden(n))
            self.emit('SELECT')
        steps = self.again(one)
        next(steps)
        select(3)
        self.load(self.hidden(1))
        self.file_op('APPEND_BEGIN')
        select(4)
        next(steps)
        self.emit('CLOSE')
        select(3)
        self.file_op('APPEND_END')
        self.emit('PACK', 0)                            # (open the new file)
        self.i = len(self.toks)

    def do_erase(self):
        self.file()
        self.file_op('FILE_ERASE')

    def do_rename(self):
        self.file('TO')
        if not self.words('TO'):
            raise Error('TO expected')
        self.file()
        self.file_op('FILE_RENAME')

    def do_zap(self):
        self.emit('PACK', 2)

    # Commands for many records. They become a loop in p-code, as if it stood in the source:
    #   GO TOP / DO WHILE .NOT. EOF() [.AND. while] / IF for / ... / ENDIF / SKIP / ENDDO

    def aside(self, what):
        """P-code that is not run here, but called later: returns where it is"""
        over = self.emit_jump('JMP')
        start = len(self.code)
        what()
        self.emit('RET')
        self.patch(over)
        return start

    def hidden(self, n):
        """A LOCAL no program can use, because of its name"""
        name = '(%d)' % n
        return 256 + self.locals[name] if name in self.locals else self.new_local(name)

    def find_scope(self):
        """The scope is behind the values, but the loop begins before them. So look ahead: notes where
        FOR and WHILE stand, and returns where the values begin. No code is written."""
        self.scope = {}
        start = self.i
        while self.peek()[0] != 'end':
            for w in ('FOR', 'WHILE', 'ALL', 'REST', 'NEXT', 'RECORD'):
                if self.word(w) and (self.i == start or self.ends_value(self.peek(-1))):
                    if w in self.scope:
                        raise Error(w + ' twice')
                    self.i += 1
                    self.scope[w] = self.i
                    if w not in ('ALL', 'REST'):
                        self.skip_expr()
                    break
            else:
                self.i += 1
        self.i = start

    def ends_value(self, t):
        """Can a value end with this token? (Else FOR, NEXT ... is the name of a variable)"""
        return t[0] in ('num', 'text', 'logic') or t == ('op', ')') or (t[0] == 'name' and t[1] not in ('WITH', 'TO'))

    def at_scope(self):
        """Is this the end of the values: the scope, TO, or the end of the line?"""
        return self.peek()[0] == 'end' or any(self.word(w) for w in ('FOR', 'WHILE', 'ALL', 'REST', 'NEXT', 'RECORD', 'TO'))

    def part(self, w):
        """The expression behind the word w of the scope"""
        keep, self.i = self.i, self.scope[w]
        self.expr()
        self.i = keep

    def records(self, body, always=False):
        """Do body() for the records of the scope; always: all of them if there is no scope"""
        sc = self.scope
        if 'RECORD' in sc:
            self.part('RECORD')
            self.emit('GO')
            return body()
        if not sc and not always:
            return body()
        if 'ALL' in sc or not ('REST' in sc or 'WHILE' in sc or 'NEXT' in sc):
            self.emit('TOP')
        if 'NEXT' in sc:
            self.part('NEXT')
            self.store(self.hidden(0))
        top = len(self.code)
        out = []
        self.emit('FUNC', FUNCTION_NO['EOF'], 0)
        self.emit('NOT')
        out.append(self.emit_jump('JF'))
        if 'WHILE' in sc:
            self.part('WHILE')
            out.append(self.emit_jump('JF'))
        if 'NEXT' in sc:
            self.load(self.hidden(0))
            self.emit('INT', 0)
            self.emit('GT')
            out.append(self.emit_jump('JF'))
            self.load(self.hidden(0))
            self.emit('INT', 1)
            self.emit('SUB')
            self.store(self.hidden(0))
        no = None
        if 'FOR' in sc:
            self.part('FOR')
            no = self.emit_jump('JF')
        body()
        if no is not None:
            self.patch(no)
        self.emit('INT', 1)
        self.emit('SKIP')
        self.emit_jump('JMP', top)
        for at in out:
            self.patch(at)

    def do_locate(self):
        self.find_scope()
        sc = self.scope
        if 'FOR' not in sc:
            raise Error('FOR expected')
        if 'NEXT' in sc or 'RECORD' in sc:
            raise Error('LOCATE with NEXT or RECORD is not there yet')

        def search():                                   # from here on; leaves .T. or .F.
            top = len(self.code)
            self.emit('FUNC', FUNCTION_NO['EOF'], 0)
            self.emit('NOT')
            out = [self.emit_jump('JF')]
            if 'WHILE' in sc:
                self.part('WHILE')
                out.append(self.emit_jump('JF'))
            self.part('FOR')
            no = self.emit_jump('JF')
            self.emit('TRUE')
            self.emit('RET')
            self.patch(no)
            self.emit('INT', 1)
            self.emit('SKIP')
            self.emit_jump('JMP', top)
            for at in out:
                self.patch(at)
            self.emit('FALSE')
        uses = self.local_uses
        start = self.aside(search)
        if 'REST' not in sc and 'WHILE' not in sc:
            self.emit('TOP')
        self.emit('LOCATE', *start.to_bytes(2, 'little'), self.local_uses > uses)
        self.emit('SETFOUND')
        self.i = len(self.toks)

    def do_continue(self):
        self.emit('INT', 1)
        self.emit('SKIP')
        self.emit('CONTINUE')
        self.emit('SETFOUND')

    def totals(self, average):
        """SUM and AVERAGE: values, then TO variables. The totals are kept in hidden variables, because a
        field can have the name of the variable"""
        self.find_scope()
        values = [self.i]
        while True:
            self.skip_expr()
            if not self.is_op(','):
                break
            self.i += 1
            values.append(self.i)
        names = self.to_names()
        if len(names) != len(values):
            raise Error('%d values, but %d variables' % (len(values), len(names)))
        for k in range(len(values) + average):
            self.emit('INT', 0)
            self.store(self.hidden(k + 1))

        def body():
            for k, at in enumerate(values):
                self.i = at
                self.load(self.hidden(k + 1))
                self.expr()
                self.emit('ADD')
                self.store(self.hidden(k + 1))
            if average:
                self.add(self.hidden(len(values) + 1), 1)
        self.records(body, True)
        if average:                                     # nothing: 0, not a division by zero
            count = self.hidden(len(values) + 1)
            self.load(count)
            self.emit('INT', 0)
            self.emit('EQ')
            no = self.emit_jump('JF')
            self.add(count, 1)
            self.patch(no)
        for k, name in enumerate(names):
            self.load(self.hidden(k + 1))
            if average:
                self.load(count)
                self.emit('DIV')
            self.store_target(name)
        self.i = len(self.toks)

    def to_names(self):
        """TO name, name ...: anywhere behind here"""
        while self.peek()[0] != 'end' and not self.word('TO'):
            self.i += 1
        if not self.words('TO'):
            raise Error('TO expected')
        names = [self.target()]
        while self.is_op(','):
            self.i += 1
            names.append(self.target())
        if not self.at_scope():
            self.end_of_line()
        return names

    def do_sum(self):
        self.totals(False)

    def do_average(self):
        self.totals(True)

    def do_count(self):
        self.find_scope()
        name, = self.to_names()[:1]
        self.emit('INT', 0)
        self.store(self.hidden(1))
        self.records(lambda: self.add(self.hidden(1), 1), True)
        self.load(self.hidden(1))
        self.store_target(name)
        self.i = len(self.toks)

    def do_pack(self):
        self.emit('PACK', 1)

    def do_replace(self):
        self.find_scope()
        while self.at_scope() and self.peek()[0] != 'end':          # REPLACE ALL name WITH ...
            w = next(w for w in ('FOR', 'WHILE', 'ALL', 'REST', 'NEXT', 'RECORD', 'TO') if self.word(w))
            if self.peek(1)[0] == 'name' and self.word('WITH', 1):  # (a field with such a name)
                break
            self.i += 1
            if w not in ('ALL', 'REST'):
                self.skip_expr()
        start = self.i

        def body():
            self.i = start
            self.replace_fields()
        self.records(body)
        self.i = len(self.toks)

    def replace_fields(self):
        while True:
            macro = None
            if self.is_op('&'):
                self.i += 1
                macro = self.i
            name, area = self.take_name(), None
            if macro and self.peek()[0] == 'tail':
                self.i += 1
            if self.is_op('->'):                        # alias->field: go there and back
                self.i += 1
                area, name = self.alias(name), self.take_name()
                self.emit('FUNC', FUNCTION_NO['SELECT'], 0)
            if not self.words('WITH'):
                raise Error('WITH expected')
            self.expr()
            if area is not None:
                self.emit('AREA', area)
                self.emit('SELECT')
            if macro:
                keep, self.i = self.i, macro
                self.macro()
                self.emit('REPLACE', 255)
                self.i = keep
            else:
                self.emit('REPLACE', self.name_no(name))
            if area is not None:
                self.emit('SELECT')
            if not self.is_op(','):
                break
            self.i += 1
        if not self.at_scope():
            self.end_of_line()

    def do_delete(self, op='DELETE'):
        if op == 'DELETE' and self.word('FILE') and self.peek(1)[0] != 'end':
            self.i += 1
            return self.do_erase()
        self.find_scope()
        if not self.at_scope():
            self.end_of_line()
        self.records(lambda: self.emit(op))
        self.i = len(self.toks)

    def do_recall(self):
        self.do_delete('RECALL')

    def do_commit(self):
        self.emit('COMMIT')

    # ---- Putting it together ----

    def colour(self):
        """SET COLOR TO text/background [, those of a GET [, border]]; without anything: as at the start"""
        if not self.words('TO'):
            raise Error('TO expected')
        pairs, name = [], ''
        if self.is_op('&', '('):                        # the letters are in a text
            if self.is_op('&'):
                self.i += 1
                self.macro_text()
            else:
                self.expr()
            self.library('_COLOR', 1)
            return self.emit('POP')
        if self.peek()[0] in ('text', 'op') and self.peek()[1] not in ('/', '+', ','):
            raise Error('SET COLOR wants the letters themselves, such as W+/B')
        while self.peek()[0] != 'end':
            name += self.take()[1]
        for i, pair in enumerate(name.split(',') if name else ()):
            found = [0, 15] if pair.rstrip('+*') == 'I' else []         # I: black on light grey, the colours turned round
            for one in pair.split('/') if pair and not found else ():
                if one.rstrip('+*') not in COLOURS or len(found) == 2:
                    raise Error('not a colour: ' + pair)
                found.append(COLOURS[one.rstrip('+*')]['+' in one])
            pairs.append(found)
        text = (pairs[0] if pairs else []) or [1, 6]
        get = (pairs[1] if len(pairs) > 1 else []) or [0, 15]
        text, get = [(p + [0])[0] * 16 + (p + [0])[1] for p in (text, get)]
        self.emit('SETTING', 5, text)
        self.emit('SETTING', 6, get)
        self.emit('SETTING', 7, 1)
        if not name or len(pairs) > 2 and pairs[2]:
            self.emit('SETTING', 8, pairs[2][0] if name else 6)     # (else the border stays as it is)

    def link(self):
        """Header, code and line table. Addresses were counted from the start of the code."""
        n = len(self.procs)
        head = self.head = 10 + 4 * n + 6 + 4 * (len(self.files) + 1)
        code = bytearray(self.code)
        i = 0
        while i < len(code):
            op, start = OPS[code[i]], i
            size = {'INT': 1, 'INTW': 2, 'NUM': 5, 'VAR': 1, 'STORE': 1, 'PRIVATE': 1, 'PUBLIC': 1, 'REF': 1,
                    'JMP': 2, 'JF': 2, 'AND': 2, 'OR': 2, 'FORTEST': 2, 'CALL': 2, 'DO': 2, 'FUNC': 2, 'ADDI': 2,
                    'TESTCALL': 2, 'GET': 4, 'BOX': 1, 'LVAR': 1, 'LSTORE': 1, 'LADDI': 2, 'LREF': 1, 'ONCE': 3, 'OPT': 1, 'FIELD': 2, 'AREA': 1, 'ALIAS': 1, 'REPLACE': 1, 'INDEX': 2, 'SETTING': 2, 'PRINTER': 1, 'ROUTE': 1, 'DIM': 2, 'FILTER': 2, 'SETKEY': 2, 'FILES': 2, 'PACK': 1, 'RELATION': 2, 'LOCATE': 3, 'CALLV': 1, 'SEQ': 3}.get(op, 0)
            if op == 'GET' and code[i + 4] & 16:
                size += 1
            if op in ('TEXT', 'PARAMS'):
                size = 1 + code[i + 1]
            if op in ('JMP', 'JF', 'AND', 'OR', 'FORTEST', 'LOCATE') or (op in ('FILTER', 'SETKEY', 'RELATION') and code[i + 1:i + 3] != b'\0\0'):
                to = int.from_bytes(code[i + 1:i + 3], 'little') + head
                code[i + 1:i + 3] = to.to_bytes(2, 'little')
            if op == 'GET' and code[i + 2:i + 4] != b'\0\0':
                to = int.from_bytes(code[i + 2:i + 4], 'little') + head
                code[i + 2:i + 4] = to.to_bytes(2, 'little')
            if op in ('ONCE', 'SEQ'):
                to = int.from_bytes(code[i + 2:i + 4], 'little') + head
                code[i + 2:i + 4] = to.to_bytes(2, 'little')
            i += 1 + size
            self.listing.append((start + head, op, bytes(code[start + 1:i])))
        for at in self.pool_refs:
            code[at:at + 2] = (PCODE_AT + head + self.pool_at).to_bytes(2, 'little')
        # The code that stays in memory comes first. The line tables and the names of the variables are behind it
        disk = [f for f in self.files if f['disk']]
        end = disk[0]['start'] if disk else len(code)
        names = bytes((len(self.names),)) + b''.join(bytes((len(x),)) + x.encode() for x in self.names)
        # With files on the disk, the line numbers are there too, in a file of their own: together they are big. The
        # name of the main program tells that; else it is empty
        lines_on_disk = b''.join(self.line_table(f, head) for f in self.files) if disk else b''
        own_name = [self.name if disk else ''] + [f.get('on_disk', f['name']) for f in self.files[1:]]
        tables = [bytes((len(x),)) + x.encode() + (b'' if disk else self.line_table(f, head)) for x, f in zip(own_name, self.files)]
        self.moved = sum(map(len, tables)) + len(names)
        lines = head + end
        out = b'KP' + bytes((VERSION, n))
        for w in (lines + self.moved, lines, lines + self.moved - len(names)):
            out += w.to_bytes(2, 'little')
        for i in range(n):
            out += (self.starts[i] + head).to_bytes(2, 'little') + bytes(self.frames[i])
        stamp = zlib.crc32(code + bytes(tables[0]) + names) & 0xffff
        out += bytes((len(self.files), len(self.files) - len(disk))) + stamp.to_bytes(2, 'little') + bytes((min(self.uses, 255), 0))
        at = lines
        for f, t in zip(self.files + [dict(start=len(code))], tables + [b'']):
            if f['start'] + head > 0xffff:
                raise Error('more than 64 KB of p-code')
            out += (f['start'] + head).to_bytes(2, 'little') + at.to_bytes(2, 'little')
            at += len(t)
        self.parts = [(self.name + '.KL', ((stamp - 1) & 0xffff).to_bytes(2, 'little') + lines_on_disk)] if disk else []
        for k, f in enumerate(self.files):
            if f['disk']:
                to = self.files[k + 1]['start'] if k + 1 < len(self.files) else len(code)
                self.parts.append((f['on_disk'] + '.KP', ((stamp + k) & 0xffff).to_bytes(2, 'little') + code[f['start']:to]))
        return bytes(out + code[:end] + b''.join(tables) + names)

    def line_table(self, f, head):
        table, pc, line = bytearray(), f['start'] + head, 0
        for at, ln in sorted(f['lines']):
            a, b = at + head - pc, ln - line
            if b < 0 or (not a and not b):
                continue
            pc, line = at + head, ln
            while a > 254 or b > 254:
                table += bytes((min(a, 255), min(b, 255)))
                a, b = a - min(a, 255), b - min(b, 255)
            if a or b:
                table += bytes((a, b))
        return bytes(table + b'\0\0')

    def list(self):
        names = {n: s for s, n in self.names.items()}
        procs = {n: s or 'main' for s, n in self.procs.items()}
        head = self.head
        at_line = {a + head: l for f in self.files for a, l in f['lines']}
        for at, op, args in self.listing:
            if op in ('VAR', 'STORE', 'PRIVATE', 'PUBLIC', 'REF', 'ADDI', 'REPLACE', 'INDEX', 'ONCE', 'OPT'):
                s = ' '.join([names[args[0]]] + [str(x) for x in args[1:]])
            elif op == 'TEXT':
                s = repr(args[1:].decode('cp437'))
            elif op in ('CALL', 'DO'):
                s = '%s %d' % (procs[args[0]], args[1])
            elif op == 'FUNC':
                s = '%s %d' % (list(FUNCTIONS)[args[0]], args[1])
            elif len(args) == 2:
                s = str(int.from_bytes(args, 'little'))
            else:
                s = ' '.join(map(str, args))
            print('%5s %5d  %-8s %s' % (at_line.get(at, ''), at, op, s))


def join_runtime(pcode, runtime):
    """The runtime, the p-code and the font behind it: one file to load and RUN. (The runtime moves
    the font, and what belongs under the I/O chips, to their places at the start; then texts may be written there.)"""
    d = os.path.dirname(runtime)
    font = open(os.path.join(d, 'ketch-font.bin'), 'rb').read()
    font += open(os.path.join(d, 'ketchram.prg'), 'rb').read()[2:]      # and the code that goes to $D000
    prg = bytearray(open(runtime, 'rb').read())
    at = prg.find(b'KETCHRT')
    if at < 0 or prg[at + 7] != VERSION:
        raise Error('this runtime does not belong to this compiler: build it again')
    where = int.from_bytes(prg[:2], 'little') + len(prg) - 2
    prg[at + 8:at + 10] = where.to_bytes(2, 'little')
    left = TEXT_END - where - len(pcode)
    over = where + len(pcode) + len(font) - LOAD_END
    if over > 0:
        raise Error('the program is %d bytes too big: put some procedures in files of their own (docs/LANGUAGE.md)' % over)
    return bytes(prg + pcode + font), len(prg), left, 0xc00 + 0x400 - len(font)


def finder(source):
    """For Compiler(): finds NAME.prg in the folder of the source, whatever the capitals"""
    folder = os.path.dirname(os.path.abspath(source))

    def find(name):
        for f in sorted(os.listdir(folder)):
            if f.upper() == name + '.PRG' and f != os.path.basename(source):
                return load_source(os.path.join(folder, f))
    return find


def start_vice(image, name):
    """As build.sh does it"""
    import glob, shutil, subprocess
    vice = shutil.which('x64sc') or next(iter(sorted(glob.glob('/Applications/vice-*/bin/x64sc'), reverse=True)), None)
    if not vice:
        raise Error('VICE (x64sc) not found: start it yourself, with this disk')
    # (-joydev2 0: else VICE can use keys such as the space bar as a joystick)
    sys.path.insert(0, os.path.join(ROOT, 'tools'))
    import vicekeys
    subprocess.Popen([vice, *vicekeys.options(vice), '+saveres', '-joydev2', '0', '-autostart', '%s:%s' % (image, name.lower())],
                     stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def one_program(source, args, out, taken=()):
    """Compile it and write its files. Returns the files for a disk: (name there, file)"""
    name = os.path.splitext(os.path.basename(source))[0]
    build = os.path.join(ROOT, 'build')
    try:
        c = Compiler(load_source(source), finder(source), name, taken)
        pcode = c.compile()
    except Error as e:
        raise Error(str(e), os.path.join(os.path.dirname(source), e.file.lower() + '.prg') if e.file else source)
    if '-w' in args:
        for w in c.warnings():
            print('%s: %s' % (source, w))
    if '-l' in args:
        c.list()
    only = '-p' in args
    out = out or os.path.join(build, name + ('.pco' if only else '.c64.prg'))
    folder = os.path.dirname(os.path.abspath(out))
    os.makedirs(folder, exist_ok=True)
    if only:
        data = pcode
    else:
        data, size, left, room = join_runtime(pcode, os.path.join(build, 'ketch-rt.prg'))
        if '-u' not in args:
            data = squeeze.squeeze(data) or data
    open(out, 'wb').write(data)
    print('%s: %d bytes of p-code%s' % (os.path.relpath(out), len(pcode), '' if only else ', runtime %d, %d free for texts' % (size, left + (c.moved if c.moved <= room else 0))))
    for n, data in c.parts:
        open(os.path.join(folder, n.lower()), 'wb').write(data)
        print('    %s: %d bytes, %s' % (os.path.relpath(os.path.join(folder, n.lower())), len(data) - 2,
              'the line numbers, for messages' if n.endswith('.KL') else 'loaded when it is called'))
    if not only:
        open(os.path.join(folder, name.lower() + '.kr'), 'wb').write(b'KR' + pcode)         # for RUN name in another program
    game = [('ketch.' + p, os.path.join(build, 'ketch%s.prg' % p)) for p, needed in (('game', c.game), ('extra', c.extra), ('text', c.textfile)) if needed]
    return [(name, out)] + game + [(n, os.path.join(folder, n.lower())) for n, _ in c.parts] + [(name + '.KR', os.path.join(folder, name.lower() + '.kr'))]


def main():
    args = sys.argv[1:]
    if '--version' in args:
        return print('C64 Ketch ' + RELEASE)
    out = args.pop(args.index('-o') + 1) if '-o' in args[:-1] else None
    files = [a for a in args if not a.startswith('-')]
    if not files or (len(files) > 1 and '-d' not in args and '-r' not in args):
        sys.exit(__doc__)
    name = os.path.splitext(os.path.basename(files[0]))[0]
    build = os.path.join(ROOT, 'build')
    try:
        on = one_program(files[0], args, out)
        if '-d' in args or '-r' in args:
            sys.path.insert(0, os.path.join(ROOT, 'tools'))
            import disk
            programs = [f for f in files[1:] if f.lower().endswith('.prg')]
            if not programs:
                on.pop()                                # (nobody needs the .KR)
            for f in programs:                          # programs that it starts with RUN: the runtime is there already
                on += [p for p in one_program(f, args, None, {n.upper() for n, _ in on})[1:] if p not in on]
            on += [('ketch.' + p, os.path.join(build, 'ketch%s.prg' % p)) for p in ('open', 'index', 'save', 'big', 'merge', 'print', 'files', 'copy')]
            on += [(os.path.basename(f), f) for f in files[1:] if f not in programs]
            image = os.path.join(build, name + '.d64')
            data = disk.image([(n, open(f, 'rb').read()) for n, f in on])
            open(image, 'wb').write(data)
            print('%s: %s' % (os.path.relpath(image), ', '.join(n.lower() for n, _ in on)))
            if '-r' in args:
                start_vice(image, name)
    except (Error, OSError) as e:
        sys.exit('%s: %s' % (getattr(e, 'file', '') or files[0], e))


if __name__ == '__main__':
    main()

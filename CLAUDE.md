# C64 Ketch - notes for AI assistants

A Clipper Summer '87 style language for the C64. Separate from C64 BASE (`../c64base`): read that for
examples, copy from it, but don't change it. `docs/LANGUAGE.md`, `docs/PCODE.md` and `README.md` tell what
there is.

## Decisions (December 2026)

- Compiler on the PC/Mac in Python, one pass, no syntax tree: one for the C64 itself may come later.
- Exact decimals, no floating point. Business programs first, games later. Stock C64; REU as an extra.
- Copy Summer '87, not Clipper 5. Only LOCAL, STATIC, := and parameters behind the name come from there: extras,
  the old ways stay as they were. Check commands in its documentation, not from memory
  (https://www.itlnet.net/programming/program/Reference/cs87/menu.html).

## Plan

Done: 1. the engine; 2. menu, form with VALID, REPLACE, COMMIT, a loop over a table; 3. one index with SEEK, small
tables in memory; 4. PICTURE and RANGE; 5. scopes (FOR,
WHILE ...), LOCATE, SUM, SET DELETED/FILTER/EXACT/DATE, PACK; 6. LOCAL and STATIC;
7. procedures from the disk (`DO name` uses name.prg). 8. work areas (SELECT, alias->field);
9. jumping in files on a 1541; 10. date arithmetic, FILE(), a slot of five smaller parts, the big sample, the manual;
11. printing; 12. arrays; 13. calculating in assembler; 14. line numbers on the disk, 100 files; 15. macros for names, the tutorial and the reference; 16. SET KEY, KEYBOARD, RANDOM(); 17. tables on the C64: CREATE, COPY,
APPEND FROM, ERASE, RENAME, ZAP, ADIR(); 18. SET RELATION, smaller indexes; 19. ACHOICE(), DBEDIT(), AFIELDS(); 20. RUN; 21. DBU (samples/dbu); 22. BEGIN SEQUENCE, SET COLOR, DATE(), TONE() and others;
23. what the programs that came with Clipper use (docs/CLIPPER.md): macros in texts, BOX, MESSAGE, TEXT ... 24. windows: SAVESCREEN(), SCROLL(), ALIAS() ... in KETCH.EXTRA. 25. the append mode of DBEDIT(). 26. whole conditions in a macro. 27. SDF and DELIMITED, in KETCH.TEXT. Agreed for later, if somebody asks: FOPEN() and the rest (in KETCH.EXTRA: 1700 bytes free).
Never: MEMOEDIT(), more indexes for a table, more names, networks, DBU itself. The Nantucket files are not ours: never copy them here.
The plan for V1: a trading game, samples/trader (its files are on build/trader.d64), and a business program that people can really use: samples/shop. Both games use KETCH.GAME (below). .KP names must differ between all samples: they are all made in build/. It is there: shop.prg (menu, settings), people.prg, goods.prg, invoice.prg (quotes, invoices, printing), money.prg (payments, who owes, what to order, GST totals). pcfiles.prg writes text files and reads them (docs/SHOP.md): readfile.prg puts the lines in INCOMING, leaveout.prg and checkin.prg look at them, takein.prg changes the shop, without an index because of the 1541.
Two tables with long records are open then: keep pcfiles.prg and common.prg small (what it doesn't need is in changes.prg), and those four in files of their own. tools/files.py (`./build.sh files shop`) copies text files from and to a disk, and translates them. tools/mkshop.py makes its example tables (ex*.dbf): change it with makeall.prg. Four tables and an invoice of 15 lines don't fit in memory together: docsave.prg and payone.prg save in two halves. The .d64 is nearly full: no DBU on it. Customers are in the order of their number in the file,
so a number is found without a second index. On a 1541 every part of the runtime that must be loaded takes 8 seconds: no FILE() or settings table where RUN can pass it on. `disk.py -keep` keeps what was entered on build/shop.d64. More in assembler if memory is needed: multiply, divide and remainder took 40% less room than in C++. Memory is short: see below.

## Memory

    $27-$42      zero page: __zeropage variables (full)   $76-$8F  for calculating (num_...)
    $0334-$03FF  calls (tape buffer)   $0400-$07FF  section low: line[], save_name ..., small variables (51 bytes free; cleared by start_up(), so not for what main() sets before that); $07F7-$07FF settings[], a fixed place because compiler/library/_color.prg POKEs there
    $0880-$964F  the runtime that is always there       (20 bytes free: tools/sizes.py, build/ketch-rt.map)
    $9650-$A2CF  the slot: KETCH.OPEN, INDEX, SAVE, BIG, MERGE, PRINT, FILES, COPY, GAME, EXTRA or TEXT (tools/pack.py tells what is free)
    $A2D0-$BCFF  p-code, loaded .KP files, then texts up to text_end; above it the table and the index, while they are open
    $0200-$0258, $02A7-$02FF, $CFE8-$CFF7  small holes with variables
    $BD00-$C3FF  cells, bind[]   $C400-$C52F  state of the selected table (dbf_state)   $C530-$CBFF  variables, stack
    $CC00  colours   $D000-$DBFF  code (KETCHRAM), line table and names if they fit   $DC00  font   $E000  picture
    $FF40-$FFDF  the line that is being printed   $FFE0  name of the printer file

PACKED. compiler/squeeze.py makes the program file a quarter smaller (45 KB becomes 35, 23 seconds less on a stock 1541); it unpacks itself in 4 seconds, and then $0801 up is as if the
old one was loaded. `-u` leaves it out. The .KR and .KP files and KETCH.* are not packed. The unpacker is at $CF00, only at the start.

SPEED. Done in assembler: numbers of 32 bits, reading and writing numbers, printing on the screen. The functions up to F_DTOS are in the order of the kind of their first value (C, N, D), so function() can check it without a
table: a new one goes at the end. EOF(), LEN() and PEEK() have a shortcut in do_FUNC(). Scrolling (95 ms a line) moves the whole picture.

INSTRUCTIONS. Each one is a routine: `op_name` in assembler for the fast ones, `do_NAME()` for the others (a fast one jumps to its do_NAME when the case
is not simple). OP_TABLE has their addresses. Oscar64 can't see those jumps, so `all_ops()` in the section `ghost`, which is not in the program (build/ketchghost.prg), calls
them all: without it their variables would share memory with others. `function()` is a switch: as routines it became bigger.

RUN. `do_RUN()` closes everything, loads NAME.KR (p-code only) over the p-code, sets font_there = 2 and jumps to the start of the runtime ($080D), as BASIC's RUN does. The p-code is always at
SLOT_END. The text for its PARAMETERS waits at $BC00, above every p-code, and is in cell 0 while the program runs. The name of the file (with .KR and a 0) is made by the compiler.

SEQUENCES. BEGIN SEQUENCE (do_SEQ()) notes sp, calls, nested and where RECOVER is in a hidden LOCAL; seq_cell is the innermost. After an error ip is at a QUIT as always, and do_QUIT() goes back to
that: only in the run() that began it, so an error in a VALID first leaves the inner run(). leave() forgets sequences of procedures that end. DATE() is cell 47 (TODAY), which RUN doesn't clear.

ROOM. `make_room(n, FOR_FILE)` can take away the p-code that runs now. Only load_file(), files() and do_use() may ask that, and the last two end with `still_there()`. All others: FOR_TEXT.

LIBRARY. `compiler/library/*.prg` are functions written in Ketch (LIBRARY in ketch.py): no resident memory. The compiler adds them as files on the disk with the name of the program in front
(CUSTOMER-DB.KP), with `_` in front for what is no function but a statement (`_MENU` for PROMPT ... MESSAGE, `_BOX`, `_COLOR`); because the offsets in them are those of one program. A file or function of the program with the same name goes first. Their PRIVATEs and helpers begin with `_`; use LOCALs, which have no
name, so that no field can hide them. The name of the user's function becomes its number (`name_to_number()`), and `_CALL(values, number)` calls it (CALLV). Speed: a SAY of a field takes 7 ms, with a picture 12.

ERRORS. `error()` only notes the number and the place, and stops the program. `report()` tells it when run() has ended, with report.h: in KETCH.OPEN for a program in one file
(so that it works without a disk), else in KETCH.BIG, which reads the line from NAME.KL. So error() may be called from code in the slot, and is cheap.

LOADED CODE. `go_far()` loads a file, `make_room()` decides what must go, `evict()` and `shift()` move the rest. `evict_()` first copies the texts in the code that
variables use; if there is no room for a copy, it throws away what stands before that text. `shift_()` turns the memory round twice (reverse()): both ways with the same code. Code can move or
disappear at every `new_text()`, not only at a call: `ip` and `base` are then changed too. The runtime keeps offsets, never
addresses in the p-code; only cells can have the address of a text in it. After `enter()` or `leave()`: `go_there()`.

WORK AREAS. The selected table is always in the same variables: section dbf_state (`now` in area.h, all of `Dbf::Table` and
`Dbf::Index`: their members are static), and `Dbf::fields`, `Dbf::rec_buf`. `select_area()` copies them below the
records of the table and brings in others. So a function that calls something with `select_area()` in it (`give_back()`, so also
`new_text()`!) finds the same table back, but the memory of tables, `text_end` and the state of the others can have moved. Only the
lowest one can change its size: `to_bottom()` first. `open()` reads the fields again: `reopen()` puts `name_no` back.

JUMPING ON A 1541 (dbf.cpp, `jump()`). `find_start()` finds the first block of a file in the directory; then it follows the links with U1 and notes
64 places (`Reader.map`, at the end of the work buffer, or behind the window of a paged index). Drives with the P command don't need it, and what
can do neither (a folder in VICE) still reads from the start. The Reader in use is copied to `rd`. A file that is written
anew: `new_file()`.

CODE AT $D000. `IN_RAM(call)` switches the I/O chips and ROMs off. Code there (section ram_code, dbf_rcode) only computes and moves
memory; `tools/checkcalls.py` knows what may call it (RAM) and what it may call (RAM_USES). It is full (13 bytes).

THE SLOT. `use_part()` loads a part if another one is there. KETCH.OPEN is in the program file already,
with start_up(), which is only needed once.
Code in the slot must never call commit(), use_part() or anything that can: it would be written over while it
runs. `tools/checkcalls.py` (in build.sh) looks for that, and for calls from one part to another. A resident function must call
`use_part()` again after anything that can load another part (append_blank() once forgot that after grow_index()). To move the slot: the regions part1-6, `region(main ...)`
and SLOT_START/SLOT_END in ketch.cpp. KETCH.SAVE is loaded at the first change, not at COMMIT, so that a missing file
costs no work. In lib/dbf: `dbf_scode` opens tables (KETCH.OPEN), `dbf_wcode` makes small indexes and writes a table to a new file (KETCH.INDEX),
`dbf_fcode` saves in place (KETCH.SAVE, the biggest: it decides how big the slot is), `dbf_bcode` makes indexes that stay on the disk (KETCH.BIG),
`dbf_mcode` puts changes in those, and opens any index (KETCH.MERGE). `changes.h`, `idxtools.h` and `filename.h` are included once for each part. Something that two parts need is there twice, or resident.

The font, line table and names come behind the p-code in the file and are moved at the start; `font_there` stays set, because at a
second RUN texts have been written over it. Only the section `bss` is cleared at the start: `cells` and `low` hold rubbish. (tests/c64 fills the memory with rubbish to find this.)

CALCULATING (num_... in ketch.cpp) is assembler: multiply, divide, remainder, rounding, lining up decimals, digits. C++ reaches it through mul_div(), cell_drop(),
cell_up() and cell_digits(), which work on cells. Cell 255 (SPARE) is free for a moment's use. It must stay off Oscar64's own zero page: see the pitfalls.

MACROS. `MACRO` looks up the name in a text (`find_name()`: first the fields, then the names of the program) and keeps its number in `macro`; the next instruction
has 255 as its name. More than one name in the text gives 255. macro_text() in ketch.py is what stands behind &, with the `tail` that the tokenizer found glued to it (&name.2). text_value() replaces &name in a text with p-code
that looks at the kind of the variable while the program runs. Fields that the program doesn't name get numbers above those of the program (use_table()).

EXPRESSIONS IN A MACRO. No code in the runtime for it. A program that has &f in a value gets the file `&` (add_pool() in ketch.py) in the part that stays in memory: __Value() and __Type(), which go the quick way
(MACRO) if there is a name in the text, and the procedure (MACRO): a jump and a reserve of POOL bytes. Else _EVAL() looks if it knows the text (six of them, and the text of the filter of each area); if not, _SCAN() cuts it
in pieces and _TRANSL() makes p-code, POKEd in the reserve. Then the jump is set to it. So after that it is as quick as any code. `_OP("ADD")`, `_FN()`, `_PROC()`, `_POOL()`, `_TABLE(k)` in these files are filled in by the
compiler (for_library()). _SCAN is compiled last, because its table has all functions of the program. Texts in the reserve are written over later: what can come out of the expression is copied (`"" + "text"`).
In the library a macro is always one name. report.h (the version with files) tells an error in `&` or NAME-EV at the line of the program that called it. `tests/expressions.py [seed]` compares random ones with the compiler.
More than 160 bytes of reserve makes EXAMPLEP.PRG of Clipper (3 KB in memory, and DBEDIT) too big.

DBU IS NEAR THE LIMIT with a table of 32 fields: FdSave with APPEND FROM needs all that dbu.prg leaves. Keep dbu.prg and fdsave.prg small (session.py tests it).

TEXT FILES (textfile.h, KETCH.TEXT; Compiler.textfile tells if the disk needs it). `_TEXTFILE(a, b, what)` does one step, text_copy() and text_append() make the loops. APPEND FROM counts the lines first, as with a table, and writes
DBFSAVE.TMP by APPEND_BEGIN and APPEND_END. A line is put in the memory of the record, so FOR sees it; after an error in that loop the wrong record is there: record_again() reads it again behind RECOVER, only in programs that need it.
line[] has 84 characters, not 256.

RELATIONS. Lazy: `sync()` moves the other table when somebody uses it (alias->field, SELECT), if the leading table is at another record than the last time.

WHEN MEMORY IS SHORT (make_room(), less_memory()): files that don't run go first; then every table takes a smaller buffer, step by step; then an index in memory moves to
the disk (`to_disk()`).

FILES (files.h, KETCH.FILES and KETCH.COPY). The compiler makes the loops, FILES does one step. A file has the number of its records in front, so they are counted
first (`again()` in ketch.py). APPEND FROM writes DBFSAVE.TMP and renames it. What both parts need is included twice (lib/dbf/newfile.h): a function in one part
can't be called from the other, and checkcalls.py looks for that by address now.

KEYS have the numbers of Clipper everywhere in the runtime, not those of lib/soft80: `next_key()`, `wait_key()`. SET KEY notes an offset in the p-code, as VALID
does; `hot_key()` calls it. READ first stores what was typed, because the procedure can use line[].
THE COLOUR MEMORY ($D800-$DBE7, 4 bits a byte) isn't used by a picture: KEYBOARD and SET KEY are there, 152 of its 500 bytes (`nibbles()`). Not while the I/O
chips are switched off.

ARRAYS. A cell of type A: v0 is the first element, D how many. Elements are ordinary cells behind the private ones (vtop) or before the public ones (ptop), so collect(), leave() and
the rest need to know nothing about them. The functions for them are in KETCH.PRINT, because there is room and a list can use them while it prints.

GRAPHICS (game.h, KETCH.GAME). SPRITE, MOVESPRITE, SHAPE, HIT, JOY, SOUND, PLOT, LINE and GLIDE. MOVESPRITE, LINE and a part of HIT are in assembler and use $76-$8F, as the calculations do.
A new function gets a name that tells what it works on (MOVESPRITE, not MOVE). WAITSCREEN() is no function: the compiler writes the loop (call() in ketch.py), so nothing is loaded and it takes no room in KETCH.GAME. The screen has 320 x 200 points (a character is 4 wide). do_FUNC() calls game() for every function from F_GLIDE on, so new ones for this part go at
the end of the list. The part is full (2 bytes free); KETCH.PRINT has room. Compiler.game tells if the disk needs it. The two pictures are at $FF40 and $FF80, the line of the printer (bank 3, pointers at $CFF8). Sprites disturb the
KERNAL's bus routines: serial_read(), serial_write(), open_file() and read_file() switch them off. The simulator has -stick N ($DC00), -stick1 N ($DC01), -held N and -held2 N (keys that are down: $CB and the keyboard matrix); it draws no sprites,
but the registers are in the memory dump. Falling Letters does 16 to 21 turns a second.

CARGO COVE (samples/cargo; bench/cove.prg is the speed test before it). A steady 25 turns a second: a turn waits for line 256 of the screen (NTSC: 232), and has 40 ms. About 6% of the turns come late in level 1, 11% with five pirates
(tests/c64 with stolen cycles added). What each turn does is balanced: a pirate "likes" in one turn and "goes" in the next. With less than 20 ms of work a turn would take one picture, so measure after a change. The maze is only in m[]: MazeText() in
covemaze.prg, or a random one from covenew.prg (4 seconds; every crossing needs two ways out). Two JOY() take 3 ms: so only in every second turn. All that Voyage() calls must stay in cargo.prg. The boat is caught by the
VIC's register 53278, which tests/c64 doesn't have. A SAY of 80 characters on line 24 scrolls the screen: use CLEAR TO.

THE SCREEN AS TEXT (extra.h, KETCH.EXTRA, for every function from F_GETLINE on; Compiler.extra tells if the disk needs it). `_GETLINE()` finds the characters again by comparing the points with the font, 2 ms each; `_PUTLINE()` puts them back;
compiler/library/_screen.prg does the rest. SAVESCREEN() gives an array: a nameless LOCAL for each place in the source (window_array()). The part can't call new_text(), so the compiler makes a text of 204 blanks first (`_ROOM()`), and text_ready() gives the end back:
only possible because that text is the last one in memory. `-buffer` in the simulator puts keys in the KERNAL's buffer (NEXTKEY(), and moments without a key).

PRINTING (printer.h, KETCH.PRINT). `route` tells where the output goes, `to_printer()` puts it in a line behind the picture, the part sends whole lines. `put()` and
`print()` are for the screen only: error() uses them, and must not lead to printing, or everything calls itself in Oscar64's eyes (that cost 900 bytes).
A drive answers for a printer that isn't there until a character is sent; then `$90` must be cleared, or the drive seems gone too. The simulator's printer: `OUT.prn`, `-noprinter`.

## Before you finish a change

`./build.sh test`: must say `all passed` twice, `0 wrong` and `all right` five times. It runs the real program file in
`tests/c64/c64.cpp`, a small simulator with interrupts, but no ROMs, and of the VIC only the line that is drawn ($D011, $D012). `-sd` makes its drive
one without block commands (SD2IEC): tables are then saved in quite another way, so test both. So the author must still try things in VICE. New instructions and functions get a program in
`tests/prg`; read what it prints before writing the `.out` file with `python3 tests/run.py -w NAME`.
A new function needs the same place in `FUNCTIONS` (ketch.py) and the `F_` list (ketch.cpp), and a line in docs/MANUAL.md and docs/REFERENCE.md:
docs/DEVELOPING.md (VS Code, VICE, finding mistakes), docs/COMPARE.md and docs/CARGO.md (how a game is made; its ```part blocks must be in samples/cargo) are tested by manual.py too. A new sample also goes in docs/SAMPLES.md. The samples are lessons: each file tells what it shows, and every procedure has a comment.
`./build.sh release` makes the zip (tools/release.py): only what is committed, built in an empty folder. `RELEASE` in ketch.py is the version; note changes in CHANGELOG.md.
The author has no real C64: docs/REALC64.md is for others who try it. Licence: MIT.
docs/REFERENCE.md must be complete by itself: users have no manual of Clipper. `tests/manual.py` checks that every statement and function is there, and compiles and runs the examples in all documents.
A new instruction: `OPS`, `do_NAME()`, OP_TABLE, `all_ops()` and `docs/PCODE.md`. `tools/speed.py` measures.

## Rules

- Nothing may switch the ROMs off before `Console::init()` has run: it installs the interrupt trampoline.
- `new_text()` can also save the table and load a part (`give_back()`), so never call it from code in the slot.
- Keep `noinline` around `run()`: it calls itself, and inlined functions make its stack frame 8 times as big.
- Any `new_text()` can move all other texts: call `text_of()` again after it. A text in use must be in a
  live cell (below `sp`, or a variable).
- Take a text off the stack (`sp--`) only after the last thing that can make room: `collect()` forgets what is above sp. (INDEX ON got a file name of rubbish.)
- Never change a text in place: cells share texts, and a cell can use only the beginning of one.
- In the compiler: what a statement gives a value (FOR, ACCEPT, MENU TO) is the variable, never a field. `load()` finds a field first: use OPT, or counter() for FOR (it compiles a program with tables twice).
- Bindings of names: use `bind_of(s)`, not `bind[s]`, outside the fast path. A field hides its variable.
- `lib/` is a copy. Changed for Ketch: DBF_MAX_RECORD 512; `fresh` in `Console::input()`; the sections of dbf.cpp,
  save() in two (save(), rewrite()), parse_date() written anew, and lower_bound(), which loads the windows while going forward.
- `run_nested()` measures Oscar64's stack ($23): from there to the next one at most STACK_NEED bytes. A big local array in
  a function that can call `run()` (SEEK has one) needs more.
- `run()` must be able to call itself (`vm_call()`): no variables of its own that must survive.
- LOCALs of a procedure that has ended are gone: what the runtime keeps for later (GETs, LOCATE) is dropped by
  leave(), see `get_depth` and `locate_depth`.
- A table can only give its memory back when it has no unsaved changes: commit() before index_memory().
- `1 << n` in the runtime costs 56 bytes: Oscar64's table `bitshift`. Use Dbf::bits[n].
- What a `jsr` inside `__asm` changes on zero page isn't always seen: it kept a pointer in $0F while a function that overwrites $0F was called. Use places it never uses
  (`checkcalls.py` looks if $76-$8F are still free), and write `ldx #0`, `ldy #0` in the same `__asm` if the jsr changes X or Y.
- `f(sp, element())`: Oscar64 takes sp before it calls element(), which changes it. Two statements.
- Machine code (`op_...`) changes nothing before it is sure it can finish, else `jmp op_slow`.

## Oscar64 pitfalls found here (commit 4a19987; more in c64base/CLAUDE.md)

All tests also pass with f7bd3d5 (26 Dec 2026), which fixes what was reported in #534, #536, #537 and #538. #535 is only partly fixed: `if (fn)` works, `if (fn != nullptr)` and the test through a union still don't at -O2.
The workarounds for the bugs below stay: not all of those were reported or tried again.

- `f(i) | f(i + 1) << 8` in one expression can lose the first result (nib_word()). `x ? *p++ : 255` can lose its condition (add_get()).

- `byte lo = rx, hi = ry; if (...) { lo = ry; hi = rx; }`: the second assignment was forgotten. Pass
  them to a function instead (`align_cells()`).
- `(bool)__asm {...}` tests four bytes of accu: write `(byte)__asm`, which only takes the first.
- An array of pointers to `__asm` functions stays empty: use `byt <name, >name` in an `__asm` block.
- `for (k = 1; k < n; k++) if (p[k] >= from) p[k] += d;` with an array of pointers used the k of the round before. Use two
  byte arrays (`p_lo`, `p_hi`).
- `for (; p != end; p++) *to++ = *p;` over more than 256 bytes wrote the second page over the first: `memcpy()`.
- `#define x now.x` is replaced for ever: give the member another name.
- The order of variables in memory isn't that of the source, not even in a section of their own.
- Static members and methods (one object only) made the table library 15% smaller than normal ones. They are defined by the class itself, not
  again in the .cpp. A class that inherits can't call functions of its namespace from static methods.
- It doesn't see that `memcpy()`/`memset()` to a section changes the variables in it, and moves their loads and stores across the call. Take
  the address from a volatile pointer, and put what comes before and after in functions of their own (`select_area()`).
- `#pragma align(x, n)` must come after the declaration of x.
- A macro with brackets in it is read as an indirect address: `lda NAME(4), y` became `lda ($00), y`, without a message.
- `return a = f(x);` isn't understood: two statements. `gets` is taken by stdio.h.

- Four copies in C to one place after another (`*(volatile int*)0x76 = px; *(volatile int*)0x78 = py;`) became a loop with a jump to one byte before it (f7bd3d5, sprite()): a crash. Copy in `__asm`.
  `checkcalls.py` now looks if every branch goes to the begin of an instruction.

## Working with the author

Plain, short text. He tests in VICE on a Mac and commits himself. Ask before downloading anything. Don't
delete his files.

# Changes

## 0.11.1 - December 2026

Better documents. The language, the compiler and the runtime are the same as in 0.11: programs don't have to be compiled again.

- What the documents said about tests, speed and old Clipper programs was sometimes more than is true: corrected
- `CREATE TABLE`, `RUN` and `BEGIN SEQUENCE` were missing in some places
- `docs/REALC64.md`: where the disks are, and what to do with little time
- Pictures in the README

## 0.11 - December 2026

Clipper programs, and files for the PC. Ketch now understands more than 99% of the statements in the programs that came with Clipper Summer '87 (`DOT.PRG` left out), and can exchange text files with a spreadsheet.

The files of an older version and of this one don't work together: compile all parts of your program again. `docs/CLIPPER.md` tells how to bring an old Clipper program over.

**Different: look if your program uses these**
- `&name` with more than a name in it, such as `"city + country"`, is calculated. It used the first name, and forgot the rest without a message
- `&name` in a text is replaced by the text in that variable: `"&file..dbf"`
- `MOD()` with negative numbers follows Clipper: the sign is that of the second number. `%` stays as it was
- `STR(123.456, 5, 2)` gives `123.5`, as in Clipper, and not stars: only when the number itself doesn't fit you get those
- F1 calls a `PROCEDURE Help` that has three parameters, without `SET KEY`
- `TYPE("a + 1")` is refused by the compiler: it wants a name
- `PUBLIC clipper` begins with `.T.`

**Repaired**
- "out of memory" while there was enough: code that had to go away for a moment couldn't, if there was no room for a copy of the texts in it
- `ACCEPT TO city` with a table open that has a field `city` changed the record. Now it changes the variable
- `FOR n = 1 TO 3` with a field `n` in the open table went on for ever
- `DBEDIT()` could forget to tell the function that the user went past the first or last record, if another key came quickly

**New**
- A whole condition or calculation in a macro: `SET FILTER TO &f`, `COUNT FOR &f`, `IF &f`, `x = &(a + b)`. The C64 translates it. `TYPE(f)` tells if it is right, and `EXTERNAL` names functions that are only used in such a text
- `COPY TO name SDF` or `DELIMITED`, and `APPEND FROM` with these: text files, to exchange data with programs on a PC. They need KETCH.TEXT, which the compiler puts on the disk
- The shop: *(F)iles for the PC*, articles, customers, invoices and payments for a spreadsheet, and articles, prices and customers back in: `docs/SHOP.md`
- `./build.sh files NAME` copies text files from `build/NAME.d64` to the PC, and `./build.sh files NAME prices.csv` puts one on it (`tools/files.py`)
- `ADIR()`: `?`, more than one `*`, `*.*` for all files, and no pattern at all
- DBU: (O)nly, (W)rite it yourself: your own condition. It also takes less memory
- `@ ... BOX`, `@ r, c` alone, `TEXT` ... `ENDTEXT`, `CLEAR GETS`, `PROMPT ... MESSAGE`, `SET MESSAGE`, `ISCOLOR()`, `INDEXEXT()`
- `INKEY(0.5)`, `ROUND(x, -2)`, `SET COLOR TO &name`, `TYPE("M->x")` and `TYPE("a[1]")`
- `M->name = value`, `GET M->name`, `&name[i]`, `&name.2`, `USE cust&year`, `INDEX ON &key` with `UPPER()` or `DTOS()` in the text
- `SAVE SCREEN`, `RESTORE SCREEN`, `SAVESCREEN()`, `RESTSCREEN()` and `SCROLL()`: windows over what is there
- `ALIAS()`, `INDEXKEY()`, `NEXTKEY()`
- `DBEDIT()`: the append mode, when the function gives 3
- `END` for `ENDIF`, `ENDDO` and `ENDCASE`; words behind these
- source files of DOS (code page 437), and settings such as `SET SCOREBOARD OFF`
- the reference told that `STR(n)` leaves the decimals out: it doesn't

## 0.10 - December 2026

Two new functions for games. Programs made with an older version go on working as they are.

- `MOVESPRITE()`: moves many sprites in one call, much quicker than one by one. `samples/bounce.prg` shows it
- `WAITSCREEN()`: waits until the picture is drawn, for smooth movement
- Cargo Cove: a fifth pirate from level 3 on, and a simpler program with `MOVESPRITE()`

## 0.9.1 - December 2026

A new game and two documents. The language, the compiler and the runtime are the same as in 0.9: programs don't have to be compiled again.

- Cargo Cove (`samples/cargo`): a maze chase game, with a boat and four pirates, in the same sea or a new one in every level
- `docs/SAMPLES.md`: all samples in one place. `docs/CARGO.md`: how a quick game is made, step by step

## 0.9 - December 2026

The first public version. Everything that was planned for version 1 is in it; it is called 0.9 because it has not run on a real C64 yet.

**The language**
- Clipper Summer '87 style: procedures, functions, private and public variables, arrays, macros, code in files that are loaded when they are called
- From Clipper 5: `LOCAL`, `STATIC`, `:=`, `ELSEIF`, `RECOVER`
- Exact decimals, dates, and errors that a program can catch

**Tables**
- Real dBASE III `.DBF` files, up to 6 at a time and 65,000 records, with an index that `SEEK` uses
- Making, changing, copying and joining them on the C64; relations, filters, totals

**Screen and paper**
- 80 columns, forms with checks, menus, lists (`ACHOICE()`, `DBEDIT()`), colours, boxes and lines
- Printing on a printer or to a text file

**Games**
- Sprites, joystick, sound, points and lines, smooth falling letters

**With it**
- A business program for a small shop, DBU for any table, a trading game, an action game and many smaller samples, all with comments
- A tutorial, a manual and a complete reference

**What to know**
- Only tested in VICE and a simulator. Tests on real hardware are very welcome: see `docs/REALC64.md`
- A program takes about a minute and a half to load on a stock 1541
- Memo fields can't be read, and a table has one index at a time, on one field

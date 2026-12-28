# The p-code of C64 Ketch

What the compiler (`compiler/ketch.py`) writes and the runtime (`runtime/ketch.cpp`) runs. Kept
simple on purpose, so that a compiler on the C64 could make it too. Not final: `VERSION` goes up
when it changes, and the runtime refuses another version.

## The file

All words are little endian. Offsets count from the first byte of the p-code.

| Offset | | |
|---|---|---|
| 0 | 2 bytes | `KP` |
| 2 | byte | version |
| 3 | byte | number of procedures |
| 4 | word | length of all of it |
| 6 | word | offset of the names of the files |
| 8 | word | offset of the names |
| 10 | 4 bytes each | the procedures: word where it starts, byte number of LOCALs, byte how many of them are parameters. Number 0 is the main program |
| then | byte | number of source files; the main program is the first |
| | byte | how many of them stay in memory; these come first |
| | word | a check number, for the files on the disk |
| | byte, 0 | how many `USE`s there are that open a table |
| | 4 bytes each | the source files: word where its code starts, word offset of its name. One more at the end, for where the last one ends |
| | | code of the files that stay in memory |
| | | the name of each source file, with its length in front. If there are files on the disk, the first is the name of the program, and the line tables are in NAME.KL. Else the first is empty, and its line table comes behind it: for each statement a byte (bytes of code since the last one) and a byte (lines since the last one). 255 in either: 255 more, and go on with the next pair. Ends with 0, 0 |
| | | names: how many, then each with its length in front. `USE` looks here which names are fields |

Behind it `ketch.py` puts the font (1 KB) and the part of the runtime that works under the I/O chips ($D000). At the start the runtime
moves these to their places, and the line tables and names behind the code there if they fit; else they stay. From there on
texts are written.

**NAME.KR** is only the p-code, behind the letters KR: for `RUN` in another program. The runtime, the font and the code at $D000 are in memory already.

**NAME.KL** has the line tables of a program with files on the disk: a word, the check number - 1, then one table for each source file. It is only read
to tell the line of an error. Without it the message has the place in the p-code instead (`ketch.py -l` shows those).

**Files on the disk.** The code of the other source files is in NAME.KP: a word, the check number + the number of the file, then the
code. Offsets count on through all files, as if their code stood behind each other, so an offset also tells the file. The code itself has no
addresses, only offsets: it runs at any place. Its texts have none either; `evict()` copies those that a variable still has.

## Values

256 cells of 6 bytes, in 6 arrays (fast on a 6502): type, D, and 4 bytes. Cells 0-47 are the value
stack, 48-254 variables. A name is a number (0-247); `bind[]` tells which cell it has now.

| Type | D | 4 bytes |
|---|---|---|
| `N` number | decimals to show * 16 + decimals it has | long |
| `C` text | length | address; third byte used by the memory manager |
| `D` date | | YYYYMMDD as a long, 0: empty |
| `L` logical | | first byte 0 or 1 |
| `U` nothing | | |
| `R` reference (only as an argument) | | first byte: the cell |

## Instructions

s: number of a name, w: word, b: byte. "Pop" takes a value off the stack.

| | | |
|---|---|---|
| 0 | QUIT | end the program |
| 1 | INT b | push 0 to 255 |
| 2 | INTW w | push a signed 16 bit number |
| 3 | NUM D, 4 bytes | push a number |
| 4 | TEXT b, bytes | push a text (it stays here, it isn't copied) |
| 5, 6 | TRUE, FALSE | |
| 7 | VAR s | push a variable |
| 8 | STORE s | pop into a variable; makes a private one if there is none |
| 9 | PRIVATE s | |
| 10 | PUBLIC s | |
| 11 | PARAMS b, s ... | give the arguments names |
| 12 | REF s | push a reference, for `DO x WITH y` and `f(@y)` |
| 13 | JMP w | go to offset w |
| 14 | JF w | pop, go if it is .F. |
| 15 | AND w | if the top is .F. go and keep it, else pop it |
| 16 | OR w | the same for .T. |
| 17-21 | ADD SUB MUL DIV MOD | |
| 22, 23 | NEG NOT | |
| 24-29 | EQ NE LT LE GT GE | = follows SET EXACT OFF: "Smith" = "Sm" is .T. |
| 30, 31 | SAME IN | == and $ |
| 32 | CALL b, b | procedure, number of arguments; leaves a result |
| 33 | DO b, b | the same without a result |
| 34 | RET | return the top value |
| 35 | RETN | return without a value |
| 36 | FUNC b, b | built-in function, number of arguments |
| 37 | PRINT | pop and show |
| 38 | NL | new line, and PRINT goes where SET CONSOLE and SET PRINT say |
| 39 | SPC | one space |
| 40 | POP | |
| 41 | ADDI s, b | variable = variable + b |
| 42 | DUP | |
| 43 | FORTEST w | pop step, limit, value: go if the FOR loop has ended |
| 44 | TESTCALL b, b | only in tests: CALL, done from C++ |
| 45 | AT | pop column and row: the cursor goes there, and PRINT to the screen |
| 46 | GET n, w, b | a field to type in, at the cursor; w: where its RANGE and VALID begin (they end with RET), or 0; b: 1 pop its PICTURE, 2 n is a LOCAL and not a name, 4 VALID uses LOCALs, 8 pop an EREF instead of a name, 2 + 8 n is a variable and never a field (M->n), 16 (with 2) one more byte: the name of the LOCAL, for READVAR() |
| 47 | READ | |
| 48 | BOX b | pop two corners; b = 1: double lines; 2: no box, but turn the characters of the first line round |
| 49 | CLEARBOX | pop two corners |
| 50 | CLS | |
| 51 | PROMPT | pop a text: a choice of the menu, at the cursor |
| 52 | MENU | pop the choice to begin at (or something else than a number), push the choice |
| 53 | WAIT | for a key |
| 54, 55 | USE, CLOSE | pop the name of a table |
| 56-59 | GO TOP BOTTOM SKIP | GO and SKIP pop a number |
| 60 | APPEND | |
| 61 | REPLACE s | pop into a field |
| 62-64 | DELETE RECALL COMMIT | |
| 65 | INDEX s, b | pop the file name; b: 0 the field, 1 UPPER(field), 2 DTOS(field) |
| 66, 67 | SETINDEX, NOINDEX | open (pop the name), close |
| 68 | SEEK | pop the value |
| 69 | REINDEX | |
| 70 | ORDER | pop 0 or 1 |
| 71 | SETTING b, b | which: 0 SOFTSEEK, 1 DELETED, 2 EXACT, 3 DATE (0 British, 1 American, 2 ANSI), 4 1: no cursor, 5 colours of text (foreground * 16 + background), 6 of a GET, 7 1: SET COLOR was used, 8 the border, 9 CLEAR GETS; the value |
| 72 | FILTER w | where the condition is (it ends with RET), or 0 |
| 73 | LOCATE w, b | note where the search is, and call it. It leaves .T. or .F. b = 1: it uses LOCALs, so it is gone when this procedure ends |
| 74 | CONTINUE | call the search of the last LOCATE again |
| 75 | SETFOUND | pop what FOUND() gives |
| 76 | PACK b | 1 PACK, 2 ZAP, 0 open the new file that APPEND FROM made |
| 77 | LVAR n | push LOCAL n |
| 78 | LSTORE n | pop into LOCAL n |
| 79 | LADDI n, b | add b to LOCAL n |
| 80 | LREF n | push a reference to LOCAL n |
| 81 | ONCE s, w | for STATIC: if variable s exists go to w, else make it (a PUBLIC one) |
| 82 | OPT s | push a variable, never a field (`M->x`), or nothing (type U) if it doesn't exist |
| 83 | FIELD a, s | push field s of the table with alias a. An alias is the number of a name, or 254 to 249: areas 1 to 6 |
| 84 | AREA a | push the number of the area with this alias; 255: the name of MACRO |
| 85 | SELECT | pop the number of an area; 0: the first without a table |
| 86 | ALIAS a | the table of this area has alias a |
| 87 | CLOSEALL | |
| 88 | PRINTER b | below 16: SET, 1 CONSOLE OFF, 2 PRINT, 4 DEVICE, + 8 for on; 130 EJECT, 131 SET PRINTER TO (pop the name), 132 and 133 the printer, device 4 or 5 |
| 89 | SAYAT | AT for a SAY: with SET DEVICE TO PRINT it is a place on paper |
| 91 | DIM s, b | pop the number of elements; make an array of name s (b = 0 private, 1 public) or of LOCAL s (b = 2) |
| 92 | ELEM | pop a number and an array, push that element |
| 93 | ESTORE | pop a value, a number and an array: store it there |
| 94 | EREF | pop a number and an array, push where the element is, for GET with b + 8 |
| 95 | GETVAL | in a RANGE: push the value of the GET |
| 96 | MACRO | pop a text: the name that the next instruction means, which has 255 as its s |
| 97 | KEYBOARD | pop a text: the keys that are pressed |
| 98 | SETKEY w | pop the number of a key: call the p-code at w (it ends with RET) when it is pressed; w = 0: no longer |
| 99 | FILES n, b | pop n values, and do what b says to files: see FILES in ketch.py and runtime/files.h |
| 100 | RELATION w | w = 0: this table leads no other any more; else pop the number of an area: it follows this one, with the value that the p-code at w gives |
| 101 | CALLV n | pop the number of a function, then CALL it with n arguments: for ACHOICE() and DBEDIT() |
| 102 | RUN | pop a text for the PARAMETERS of the other program and the name of its file with a 0 behind it: close all tables, load that p-code in the place of this, and start |
| 103 | SEQ l, w | BEGIN SEQUENCE: note in LOCAL l how things are; after an error go on at w |
| 104 | SEQEND | the sequence is over |
| 105 | BREAK | an error on purpose |
| 90 | ROUTE b | where PRINT goes from here: 0 as for `?`, 1 the screen (WAIT) |

Commands with a scope (`REPLACE ... FOR`, `COUNT`, `SUM` ...) have no instructions of their own: the compiler writes
the loop. It keeps numbers in LOCALs without a name.

LOCALs are cells one after another, from `fbase` on; the parameters come first. Those of the caller stay where they are.
Expressions that the runtime calls later (VALID, the search of LOCATE) use the LOCALs of their own procedure.
A STATIC is a variable with a name such as `#1`, which no program can use.

`VAR` gives the field if the open table has one with that name, else the variable. `STORE` always
goes to the variable.

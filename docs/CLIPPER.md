# From Clipper Summer '87 to the C64

You have a program written in Clipper Summer '87, or one of the programs that came with it. Can it run on a C64? Often a part of it can. This document tells how to try, what the compiler says, what to change, and how far the
programs of Clipper itself come.

`LANGUAGE.md` is the short list of what there is, `REFERENCE.md` has the details.

## Trying it

    python3 compiler/ketch.py old.prg -r customer.dbf

That compiles `old.prg`, makes a disk with it and with the table, and starts VICE. The file can stay as DOS left it: with the characters of the PC (code page 437), and with Ctrl-Z at the end. The `.DBF` files can stay as they are too.
Indexes can't: an `.NTX` is of no use here, so make them again with `INDEX ON`.

The compiler stops at the first thing it doesn't know, with the line. Change that, and compile again. **What it doesn't know is an error, not something it leaves out.** What works in another way without a message is in
[Look out for these](#look-out-for-these).

A program that wants something from the command line of DOS gets it from another program:

```ketch
* start.prg: what INDEX CUSTOMER did in DOS
RUN index WITH "customer"
```

    python3 compiler/ketch.py start.prg -r index.prg customer.dbf

## What can stay as it is

Besides the language itself, tables, forms and menus:

| | |
|---|---|
| `"&file..DBF"`, `USE cust&year` | a macro in a text or a file name |
| `&name[i]`, `&name.2` | the name of an array in a macro, a name of parts |
| `SET FILTER TO &f`, `FOR &f`, `IF &f`, `x = &f`, `&(f)` | with a whole condition or calculation in the text, up to some 140 characters. It is translated on the C64: see [Macros](REFERENCE.md#macros) |
| `TYPE(f)`, `EXTERNAL name` | `TYPE()` tells if such a text is right: `UE`, `UI` and `U` as in Clipper |
| `INDEX ON &key` | if the key is one field, or `UPPER(field)` or `DTOS(field)` |
| `M->name = value`, `GET M->name` | always the variable |
| `END` | for `ENDIF`, `ENDDO` and `ENDCASE`; words behind these don't matter |
| `@ r, c` alone, `@ ... BOX` | |
| `PROMPT ... MESSAGE`, `SET MESSAGE` | |
| `TEXT` ... `ENDTEXT` | |
| `CLEAR GETS` | also to end a form from a key |
| `SAVESCREEN()`, `RESTSCREEN()`, `SCROLL()` | for windows |
| `DBEDIT()` with a function | all return values, the append mode too |
| `ALIAS()`, `INDEXKEY()`, `NEXTKEY()` | |
| `SET COLOR TO &c`, `SET COLOR TO I` | |
| `PROCEDURE Help` with three parameters | F1 calls it |
| `SET SCOREBOARD OFF`, `SET BELL ON` ... | they do nothing: see [SET CONFIRM and others](REFERENCE.md#set-confirm-and-others) |
| `IF clipper`, after `PUBLIC clipper` | `.T.` |

## What to change

| In Clipper | On the C64 |
|---|---|
| `SAVE SCREEN` | it is there, but takes up to 2.5 KB. With a table open, use `SAVESCREEN()` for the window only |
| `INDEX ON lastname + city` | one field. Make an extra one with both in it |
| `INDEX ON lastname` | `INDEX ON UPPER(lastname)`, and `SEEK` with capitals |
| `SET INDEX TO one, two` | one index at a time; the others are made again when they are opened |
| memo fields, `MEMOEDIT()`, `MEMOREAD()` | a second table, with a record for each line |
| `FOPEN()`, `FREAD()` | a table |
| `DELIMITED WITH '` | the character between quotes: `DELIMITED WITH "'"` |
| `RUN` a DOS command | not possible; `RUN` starts another Ketch program |
| `SET CONFIRM OFF` | leave it out: a full field waits for RETURN |
| networks | leave it out: nobody else is using the disk |

**Size.** A program has at most 248 names of variables, 207 variables and array elements at the same time, and 6 tables. A text has at most 255 characters. With `SET PROCEDURE` all is in memory; procedures in files of their own are loaded
when they are called, so a big program is better cut in such files. See [Bigger programs](MANUAL.md#14-bigger-programs).

**Keys.** RUN/STOP is Esc, CLR/HOME is Home and with SHIFT it is End: they give the numbers of the PC, as the cursor keys do. PgUp and PgDn don't exist, so a test for `LASTKEY() = 18` is never true; `ACHOICE()` and `DBEDIT()` take `-` and `+`
instead.

## Look out for these

These compile and run, but not in the same way:

- **Dates** are DD/MM/YYYY at the start; Clipper begins with MM/DD/YY. Put `SET DATE AMERICAN` at the top if the program counts on that. The year always has four digits, so `SUBSTR(DTOC(d), 7, 2)` is "19" or "20".
- **`DATE()`** is empty until the program sets it.
- **`&f`** with more than a name is slow the first time: a second, and ten more on a stock 1541. In a loop that uses many different texts it is slow every time.
- **`FILE("name")`** without an ending looks for NAME.DBF.
- **`INKEY(t)`** with 0.5 in t waits for ever; `INKEY(0.5)` is right.
- **`STR(field)`** is as wide as `?` shows a number, not as wide as the field. With `LTRIM()` around it there is no difference.
- **Numbers** are exact decimals: `1 / 3 * 3` is 0.999999. Use `ROUND()`.
- **Changes in a table** are on the disk after `COMMIT` or `CLOSE`, and in between only when some memory is full.

## The programs that came with Clipper

Clipper Summer '87 came with 23 source files. They are copyright Nantucket and not in this package, but who has Clipper can try them. This is how far they come, unchanged, in December 2026:

| | |
|---|---|
| **Runs** | |
| `MENU.PRG` | a menu with messages, a menu in a menu, and cursor keys that go to the next one |
| `INDEX.PRG` | makes an index with a key that you type. Start it as above. The key must be one field: `UPPER(lastname)` |
| `EXAMPLEP.PRG` | functions, and a `BROWSE()` for any table, in a window. It has no program of its own: put `SET PROCEDURE TO examplep` in yours. Cursor down past the last record adds one. With an index on a text, RETURN on a field stops with "out of memory": all of it stays in memory, and then there is no room to translate `UPPER(lastname)` |
| **Runs, with one function taken out** | |
| `APNDXJ.PRG` | functions for time, texts and numbers. Take out `Multi_form`: it needs `SET FORMAT` |
| **Understood, but of no use here** | |
| `ERRORSYS.PRG`, `ALTERROR.PRG` | what Clipper calls after an error. Only `NETERR()`, `DOSERROR()` and `ALTD()` are not there, but Ketch has [BEGIN SEQUENCE](REFERENCE.md#begin-sequence) for this |
| **They need files or long texts** | |
| `PHILES.PRG`, `README.PRG`, `ME.PRG` | `FOPEN()`, `MEMOREAD()`, `MEMOEDIT()` |
| **Networks** | |
| `LOCKS.PRG`, `NETWORK.PRG` | |
| **Too big** | |
| `DBU.PRG` and seven more | 384 names and more than 700 array elements, with 38 KB of p-code. `samples/dbu` was written for the C64 and does much of the same |
| `RLFRONT.PRG`, `RLBACK.PRG`, `RLDIALOG.PRG` | the maker of reports: 276 names, and files that only Clipper uses |
| `DOT.PRG` | the dot prompt: more than 248 names, and macros with parts of statements in them |

Of the 7,400 statements in them, `DOT.PRG` left out, the compiler understands more than 99%. So for a program of your own the chance is better than this table looks: what stops these are a few things that they use everywhere.

"Runs" means: in the simulator of the tests. If you try one on a real C64, please tell.

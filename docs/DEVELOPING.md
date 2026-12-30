# Working with VS Code and VICE

How to set up your computer, and how a program goes from an idea to a disk: write, compile, run, look what went wrong, and again. It has been tried on a Mac. On Linux it is the same; on Windows use WSL for the
scripts, or type the commands yourself.

## 1 What you need

| | What for |
|---|---|
| [VS Code](https://code.visualstudio.com) | writing the source. Any other editor works too |
| Python 3 | the compiler runs in it. `python3 --version` tells if it is there |
| [VICE](https://vice-emu.sourceforge.io) | the C64 on your screen. Ketch looks for `x64sc` in the PATH and in `/Applications/vice-...` |
| [Oscar64](https://github.com/drmortalwombat/oscar64) | only to build Ketch itself: once, and again after a new version of Ketch. The zip of a release has it ready made |

With the zip you are ready: `python3 compiler/ketch.py samples/hello.prg -r` must show an invoice in VICE. With the source from GitHub, in the folder of Ketch:

    ./build.sh                      build Ketch and its samples (this needs Oscar64)
    ./build.sh run customer         does it all work? Then a program with customers appears in VICE

**In VS Code:** open the folder of Ketch (File, Open Folder). For colours in the source search the extensions for *Harbour*: that is a modern Clipper, and its files end in `.prg` too. It knows more than Ketch does, so
switch off its own checks if it complains (`"harbour.validating": false` in the settings): the compiler of Ketch decides what is right.

## 2 Compile and run with one key

The folder has the tasks for it in `.vscode/tasks.json`. Open a `.prg`, and choose Terminal, Run Task:

| Task | What it does |
|---|---|
| **Ketch: compile** | only looks if it is right. A mistake is underlined in the source |
| **Ketch: run in VICE** | compiles it, makes a disk with it and with all tables (`.dbf`) in the same folder, and starts it in VICE |
| **Ketch: warnings** | also tells which variables were not declared |
| **Ketch: get the tables back** | copies the tables from the disk in `build` to the folder of your program. The old ones stay there as `.dbf.old` |

Cmd + Shift + B (Ctrl + Shift + B) is `./build.sh run`: it builds Ketch itself. To run your own program with one key, add this with *Preferences: Open Keyboard Shortcuts (JSON)*:

```json
{ "key": "f5", "command": "workbench.action.tasks.runTask", "args": "Ketch: run in VICE", "when": "resourceExtname == .prg" }
```

Give each program a folder of its own, with its tables. The tasks work on the file that is open: with a program in more files that must be the main one.

## 3 From idea to disk

1. **Make the tables.** `python3 tools/makedbf.py my/stock.dbf "code C 6, name C 24, stock N 5, price N 8 2"`, or save a sheet as `.dbf` in LibreOffice. DBU (`./build.sh run dbu`) changes them on the C64.
2. **Write a little,** and run it. A menu with one choice that works is a good first step.
3. **Compile.** The compiler stops at the first mistake and tells file and line: `my/stock.prg: line 12: a value is expected here`.
4. **Run it** in VICE, and try to break it: empty fields, RUN/STOP, a wrong date, an empty table.
5. **Put big procedures in files of their own,** when the compiler tells that less than some 3,000 bytes are free.
6. **Try it at the real speed.** VICE can load faster than a real 1541: look at the settings of the drive (true drive emulation on, no warp).
7. **Give it away:** `build/my.d64` is a disk that works in VICE. On a real C64 it should work too, but that has not been tried yet: see [REALC64.md](REALC64.md).

**Mind your data.** Each run makes a **new disk** from the tables in your folder. What you typed in VICE is only on the old one: use *get the tables back* first, if you want to keep it.

**Close VICE before you run again.** Else it can still have the old disk.

## 4 Finding mistakes

There is no debugger that goes through the source step by step. In practice these are enough:

**Read the message.** It has the file and the line: `Error in INVOICE, line 12: wrong type`. What each message means is in the [reference](REFERENCE.md#messages). `place 1234` instead of a line: the file with the line numbers (`.KL`) isn't on the disk.

**Let the compiler warn.** `-w` tells which procedures change a variable that they have not declared. Most strange mistakes in dBASE and Clipper programs come from that.

**Show what happens.** A line that you put in, and take out later:

```ketch
x = 5
? "here", x, VALTYPE(x)
```
```output
here          5 N
```

**Keep a log** if the screen is in use by a form. This procedure adds a line to a table, which you can read afterwards with DBU or on the PC:

```ketch
PUBLIC logging := .T.
DO Log WITH "begin"
USE customer
DO Log WITH "customers: " + LTRIM(STR(LASTREC()))
CLOSE DATABASES
USE log
? LASTREC(), text

* Add a line to log.dbf. logging = .F. switches it off
PROCEDURE Log(s)
LOCAL old := SELECT()
IF logging
   SELECT 0
   IF FILE("log.dbf")
      USE log
   ELSE
      CREATE TABLE log (time N(8, 2), text C(40))
   ENDIF
   APPEND BLANK
   REPLACE time WITH SECONDS() % 10000, text WITH s
   USE
   SELECT (old)
ENDIF
RETURN
```
```output
         2 begin
```

**Look at one piece.** Write a program of five lines that only calls the procedure that goes wrong.

**Catch it.** Between `BEGIN SEQUENCE` and `RECOVER` an error doesn't end the program; `MESSAGE()` tells what it was, and you can show your variables there.

**Look at the tables.** They are normal `.dbf` files: get them back from the disk and open them in LibreOffice.

**Memory or speed?** The compiler tells how much memory is free. `SECONDS()` before and after a piece tells how long it takes; [How long things take](REFERENCE.md#how-long-things-take) helps to choose a quicker way.

**Deeper.** `python3 compiler/ketch.py my.prg -l` lists the p-code with its lines. The monitor of VICE shows the memory of the C64; what is where is in `PCODE.md` and at the top of `runtime/ketch.cpp`. You only need that if you work on Ketch itself.

## 5 Working on Ketch itself

The compiler is one file in Python, `compiler/ketch.py`. The runtime is C++ for Oscar64, with the fast pieces in assembler, in `runtime` and `lib`. After a change: `./build.sh`, and `./build.sh test` for all tests, which takes some ten minutes.
`tests/prg` has small programs with what they must print; that is the easiest place to add one of your own. Functions can also be written in Ketch: see `compiler/library`.

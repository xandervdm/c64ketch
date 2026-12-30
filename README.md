# C64 Ketch

**Write business programs and games for the Commodore 64, in one simple language.** Ketch is in the style of dBASE III and Clipper Summer '87, which
ran many small businesses in the eighties. You write on a PC or Mac; the program runs on a stock C64 with a disk drive.

```
USE customer
INDEX ON UPPER(lastname) TO custname
SEEK "SMITH"
IF FOUND()
   @ 5, 10 SAY "Balance" GET balance PICTURE "99,999.99" RANGE 0,
   READ
   COMMIT
ENDIF
SUM balance TO total FOR country = "Canada"
? "Together", total
```

![The orders of a customer, in 80 columns](docs/images/orders.png)

![A chart of the months](docs/images/months.png)

**And games.** This is Cargo Cove, one of the samples:

![A boat, four pirates and the cargo between the islands](docs/images/cargo.png)

And this is a whole game: catch what falls, faster and faster, until you miss.

```ketch
LOCAL x := 150, fx := 160, fy := 0, points := 0
CLEAR
* SHAPE() draws a picture for a sprite, right here in the source: # is a point, a dot is empty
SHAPE(1)                                        && picture 1: the plate
SHAPE(1, 1, "##....................##")
SHAPE(1, 2, ".##..................##.")
SHAPE(1, 3, "..####################..")
SHAPE(2)                                        && picture 2: what falls
SHAPE(2, 1, "..##..")
SHAPE(2, 2, ".####.")
SHAPE(2, 3, "######")
SHAPE(2, 4, ".####.")
* SPRITE() puts it on the screen: number, x, y, colour, picture. What is behind it stays as it is
DO WHILE fy < 190
   x = MIN(MAX(x + JOY(0, "X") * 5, 0), 296)    && the arrow keys; JOY(2, "X") is the joystick
   fy = fy + 2 + points / 5                     && faster and faster
   SPRITE(1, x, 180, 3, 1)
   SPRITE(2, fx, fy, 7, 2)
   IF HIT(1, 2)
      points = points + 1
      SOUND(880, 4)
      fx = RANDOM(300)
      fy = 0
   ENDIF
ENDDO
SPRITE(0)
CLEAR TYPEAHEAD
@ 12, 30 SAY "You have " + LTRIM(STR(points)) + " points"
```

- **Tables** in real `.DBF` files, which Excel and LibreOffice can read, with an index to find things quickly
- **Making tables** on the C64 itself, copying them, and adding one to another
- **Forms** with checked input, **menus**, and **80 columns** on the screen
- **Exact decimals**: amounts are always right to the cent
- **Dates**, arrays, macros, up to six tables at a time, and printing to a printer or a text file
- **Games**: sprites that you draw in the source, joystick, sound, lines and points
- **Text files** for a spreadsheet, and back: `COPY TO list.csv DELIMITED`
- **Old Clipper programs**: often a part of one can run, after some changes. How far you come is in [docs/CLIPPER.md](docs/CLIPPER.md)
- **Big programs**: parts are loaded from the disk when they are needed, up to some 4,000 lines

**New here? Begin with [docs/TUTORIAL.md](docs/TUTORIAL.md):** in an evening you make a program for the stock of a small shop. **For games:** [docs/CARGO.md](docs/CARGO.md) builds one step by step.

| | |
|---|---|
| [docs/TUTORIAL.md](docs/TUTORIAL.md) | getting started, step by step |
| [docs/MANUAL.md](docs/MANUAL.md) | the whole language explained, with examples |
| [docs/REFERENCE.md](docs/REFERENCE.md) | the whole language: how it works, every statement and function with examples, graphics and sound for games, all messages, what takes how long |
| [docs/SAMPLES.md](docs/SAMPLES.md) | all samples: what they are, how to start them, and how to play the games |
| [docs/SHOP.md](docs/SHOP.md) | the sample shop and a spreadsheet: files from the C64 to the PC and back |
| [docs/CARGO.md](docs/CARGO.md) | how a quick game is made, from one boat to Cargo Cove |
| [docs/LANGUAGE.md](docs/LANGUAGE.md) | for those who know Clipper: what works, and what differs |
| [docs/CLIPPER.md](docs/CLIPPER.md) | how to bring a Clipper program to the C64, and how far the programs that came with Clipper come |
| [docs/DEVELOPING.md](docs/DEVELOPING.md) | VS Code and VICE: setting up, compiling with one key, finding mistakes |
| [docs/COMPARE.md](docs/COMPARE.md) | the same small programs in BASIC and Ketch |
| [docs/PCODE.md](docs/PCODE.md) | how it works inside |

**It is young.** It has been tested in VICE and in a simulator, but not on real hardware yet.

## Getting it

Download the zip under [Releases](https://github.com/xandervdm/c64ketch/releases), and read `START.txt` in it. It has the disks with all samples, ready for VICE, and the compiler with the runtime already built: you only need Python 3.

## Building it

This is for who wants to change Ketch itself, or takes the source from here.


You need Python 3 and the [Oscar64](https://github.com/drmortalwombat/oscar64) compiler, in the PATH or in `$OSCAR64`. For the tests also a C++ compiler (`c++`).

    ./build.sh            build the runtime, the samples and their disks in build/
    ./build.sh run        ... and start samples/customer.prg in VICE
    ./build.sh run big    a loop over 1,500 records, an index, and SEEK. Also: shop (a complete business program), trader, letters, cargo and catch (games), bounce (sprites), orders (two tables), look (any table), dbu (for all your tables), guess (a small game), menu (starts those three), hello, bench (the speed test; "bench basic" on
                          the same disk is its twin in BASIC V2)
    ./build.sh run customer print   ... what is printed goes to build/printer.txt when VICE ends
    ./build.sh files shop           copy the text files of build/shop.d64 to build/files/shop; with a file name behind it: put that on the disk
    ./build.sh test       test everything
    ./build.sh release    pack the zip for a release: build/c64ketch-VERSION.zip

VICE is started with its own symbolic keymap, plus `+` and `-` of the numeric keypad (`tools/vicekeys.py` makes `build/vice.vkm`). If you start VICE yourself, choose that file under
Settings, as the user symbolic keymap.

## Your own program

    python3 compiler/ketch.py my.prg -r customer.dbf        compile it, put it on a disk with this table, start VICE
    python3 tools/makedbf.py customer.dbf "name C 20, balance N 10 2"      make a table

`-r` and `-d` make a new disk each time: what was entered on the old one is gone, unless you copy the table back first (`c1541 -attach build/my.d64 -read customer.dbf customer.dbf`).

`python3 compiler/ketch.py my.prg` makes `build/my.c64.prg`: one file with the
runtime in it, ready to LOAD and RUN. `python3 compiler/ketch.py my.prg -d customer.dbf` also makes a disk, `build/my.d64`, with all that it
needs. By hand: if it uses tables, copy `build/ketchopen.prg`, `ketchindex.prg`,
`ketchsave.prg`, `ketchbig.prg`, `ketchmerge.prg`, `ketchprint.prg`, `ketchfiles.prg` and `ketchcopy.prg` to its disk too (and `ketchgame.prg` for a program with graphics, `ketchextra.prg` for one with windows, `ketchtext.prg` for one with `SDF` or `DELIMITED`), as KETCH.OPEN, KETCH.INDEX and so on (`tools/disk.py` can do that, see `build.sh`), and the `.kp` and `.kl` files that the
compiler made: the parts that are loaded when they are called (see `docs/LANGUAGE.md`, More than one source file). (`.prg` is source on the PC and a program on the C64: that is
why the result is called `.c64.prg`.)

## What is where

| | |
|---|---|
| `compiler/ketch.py` | the compiler |
| `compiler/squeeze.py` | packs the finished program, which unpacks itself: it loads quicker (`-u`: don't) |
| `compiler/library` | functions written in Ketch itself: `ACHOICE()`, `DBEDIT()`, `AFIELDS()`, and what translates a condition in a macro |
| `runtime` | the runtime, in C++ for Oscar64: `ketch.cpp` runs the p-code, `tables.h`, `forms.h`, `pictures.h` |
| `lib` | the 80 column screen and the .DBF library, copied from C64 BASE |
| `samples`, `bench` | programs to try: [docs/SAMPLES.md](docs/SAMPLES.md) tells about all of them, and [docs/CARGO.md](docs/CARGO.md) how a game is made. `customer.prg`, with fifteen more files, is a complete program: customers, orders, payments, invoices, lists, totals. `look.prg` shows and changes any table. `guess.prg` is a small game. `trader` is a bigger one, Seven Harbours: buy, sail and sell, with a ship as a sprite, colours and sound. `letters` is a fast one, Falling Letters, for one or two players: shoot the letters of a word. Its idea comes from "Alphabet Cadet" by John Ryan (RUN magazine, July 1988); the program is new. `cargo` is Cargo Cove: a boat collects crates between islands, chased by four pirates. `shop`: customers, articles and stock, quotes and invoices, payments, lists and totals for a small business. `dbu`: a program for all your tables, to change records and fields, find, sort, print. `tutorial`: the program of the tutorial |
| `tests` | `prg`: programs and what they must print; `session.py`: with screen, keys and disk; `random_numbers.py`: random calculations, compared with Python; `indexes.py`: random programs against a model; `files.py`: random programs with their procedures on the disk; `areas.py`: random programs with more tables; `expressions.py`: random calculations in macros; `manual.py`: the examples in the documents; `c64`: the simulator they run in |
| `tools` | `runhere.py`: run a program with the tables in its folder (for VS Code); making tables, disk images, the speed measurement, what takes the memory; `files.py`: text files between a disk and the PC |
| `docs/REALC64.md` | a checklist for who tries Ketch on a real C64 |

## How this was made

Ketch is my idea: I wanted Clipper on a C64, to write real programs for it. I decided what it should do, and tried it out at every step. Most of the code and documentation was
written by Claude, Anthropic's AI model, working to my direction.

You don't have to take its quality on trust. The source is all here, with comments, and `./build.sh test` runs everything: small programs, whole ones with their screens, keys and disks, hundreds of random calculations
and some seventy random programs. So far Ketch has only been tested in VICE and in a simulator, not on real hardware. If something doesn't work, please open an issue.

It builds on the work of others: the [Oscar64](https://github.com/drmortalwombat/oscar64) compiler, and the "soft80" character set from cc65 by Groepaz/Hitmen. The 80 columns and the tables come from my C64 BASE.

Xander

## Licence

C64 Ketch is free software under the MIT licence: see [LICENSE](LICENSE). What you write with it is yours: you can give away or sell your programs, with or without their source.
Work by others in it, the font and the libraries of Oscar64, is in [THIRD-PARTY.md](THIRD-PARTY.md).

# C64 Ketch

A language in the style of dBASE III and Clipper Summer '87 for writing Commodore 64 programs. The
compiler runs on a PC or Mac (Python 3); the program runs on a stock C64.

**An experiment.** It has variables, procedures, menus, forms with checked input, and tables
(standard `.DBF` files), each with an index. It prints to a printer or a text file. **`docs/MANUAL.md` is the manual of the language**; `docs/LANGUAGE.md`
is the short list of what works.

    ./build.sh            build the runtime, the samples and two disks in build/
    ./build.sh run        ... and start samples/customer.prg in VICE
    ./build.sh run big    a loop over 1,500 records, an index, and SEEK. Also: orders (two tables), hello, bench (the speed test; "bench basic" on
                          the same disk is its twin in BASIC V2)
    ./build.sh run customer print   ... what is printed goes to build/printer.txt when VICE ends
    ./build.sh test       test everything

Your own program: `python3 compiler/ketch.py my.prg` makes `build/my.c64.prg`: one file with the
runtime in it, ready to LOAD and RUN. `python3 compiler/ketch.py my.prg -d customer.dbf` also makes a disk, `build/my.d64`, with all that it
needs. By hand: if it uses tables, copy `build/ketchopen.prg`, `ketchindex.prg`,
`ketchsave.prg`, `ketchbig.prg`, `ketchmerge.prg` and `ketchprint.prg` to its disk too, as KETCH.OPEN, KETCH.INDEX and so on (`tools/disk.py` can do that, see `build.sh`), and the `.kp` files that the
compiler made: the parts that are loaded when they are called (see `docs/LANGUAGE.md`, More than one source file). (`.prg` is source on the PC and a program on the C64: that is
why the result is called `.c64.prg`.)

| | |
|---|---|
| `compiler/ketch.py` | the compiler |
| `runtime` | the runtime, in C++ for Oscar64: `ketch.cpp` runs the p-code, `tables.h`, `forms.h`, `pictures.h` |
| `lib` | the 80 column screen and the .DBF library, copied from C64 BASE |
| `docs/MANUAL.md` | the manual of the language: explanation, examples, all statements and functions |
| `docs/LANGUAGE.md` | for those who know Clipper: what works, and what differs from Summer '87 |
| `docs/PCODE.md` | the p-code between the two |
| `samples`, `bench` | programs to try. `customer.prg`, with fourteen more files, is a complete program: customers, orders, payments, invoices, lists, totals |
| `tests` | `prg`: programs and what they must print; `session.py`: with screen, keys and disk; `indexes.py`: random programs against a model; `files.py`: random programs with their procedures on the disk; `areas.py`: random programs with more tables; `manual.py`: the examples in the manual; `c64`: the simulator they run in |
| `tools` | disk images, the speed measurement, what takes the memory |

The tests need a C++ compiler (`c++`). Building the runtime needs [Oscar64](https://github.com/drmortalwombat/oscar64).

# Changes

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

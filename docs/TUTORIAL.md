# Getting started with C64 Ketch

In this tutorial you write a real program for the Commodore 64: the stock of a small shop. It has a menu, a form that checks
what is typed, a list, a search, and an order list on paper. You need no experience with dBASE or Clipper. Some BASIC helps, but isn't needed.

It takes an evening. At the end you know enough to write a program for your own club, collection or business.

**The steps:** [1 What you need](#1-what-you-need) · [2 Hello](#2-hello) · [3 A table](#3-a-table) · [4 A list](#4-a-list) ·
[5 A menu](#5-a-menu) · [6 The program in pieces](#6-the-program-in-pieces) · [7 A form](#7-a-form) · [8 Find and change](#8-find-and-change) ·
[9 The order list, on paper](#9-the-order-list-on-paper) · [10 On a real C64](#10-on-a-real-c64) · [11 What now?](#11-what-now)

---

## Why this language?

In the eighties, many small businesses ran on dBASE and Clipper. The reason was simple: what takes pages in BASIC is one line here.

| You want | In BASIC V2 | In Ketch |
|---|---|---|
| a file with customers | sequential or relative files, your own layout | `USE customer` |
| find Smith | read them all, or write a sort yourself | `SEEK "SMITH"` |
| a form with checked fields | a routine for every key | `@ 5,10 GET name`, `READ` |
| calculate with money | floating point, where small errors can creep in | exact decimals: always right to the cent |
| the total of all that isn't paid | a loop | `SUM amount TO total FOR .NOT. paid` |

The screen has 80 columns, and the tables are real `.DBF` files: Excel, LibreOffice and every database program can read them.

You write on a PC or Mac, in any text editor. ([DEVELOPING.md](DEVELOPING.md) tells how to do it with VS Code; [COMPARE.md](COMPARE.md) shows Ketch beside BASIC.) A compiler makes a C64 program of it, which runs on an ordinary C64 with a disk drive.

---

## 1 What you need

- A PC or Mac with **Python 3**.
- **VICE**, the C64 emulator, to try your programs. (Or a real C64: step 10.)
- The folder of **C64 Ketch**. The zip of a release is ready to use. If you took the source from GitHub, the runtime must be built once: that is the part
  of every program that does the work. It needs the Oscar64 compiler; `README.md` tells how. Type this in a terminal, in the folder of Ketch:

```
./build.sh
```

If `build/ketch-rt.prg` is there, you are ready.

---

## 2 Hello

Make a folder for your own programs, for example `shop`, next to the others in the folder of Ketch. In it, make a text file `hello.prg`:

```ketch
? "Hello from the C64"
? "12 ropes of 39.50 are", 12 * 39.50
```
```output
Hello from the C64
12 ropes of 39.50 are        474.00
```

`?` means: print on a new line. Now let the compiler make a C64 program and start it in VICE:

```
python3 compiler/ketch.py shop/hello.prg -r
```

`-r` makes a disk, `build/hello.d64`, and starts VICE with it. After a while you see the two lines in 80 columns. (If VICE isn't found, start it yourself and
attach that disk. Then: `LOAD"HELLO",8,1` and `RUN`.)

**Did you make a typing error?** The compiler tells the line and what is wrong. Try it: leave out a quote.

---

## 3 A table

A shop has articles, and of each article you want to know the same things. That is a **table**: every article is a **record**, and
the things you know of it are its **fields**.

| CODE | NAME | STOCK | MINIMUM | PRICE | ORDERED |
|---|---|---|---|---|---|
| ANC01 | Anchor 5 kg | 4 | 2 | 89.00 | |
| CMP02 | Compass | 1 | 3 | 149.00 | 18/12/2026 |

For each field you decide what goes in it:

| | | for example |
|---|---|---|
| `C 24` | text, at most 24 characters | a name; also a phone number: you don't calculate with it |
| `N 5` | a number, 5 wide | a quantity |
| `N 8 2` | a number, 8 wide, 2 of them decimals | an amount, up to 99999.99 |
| `D` | a date | |
| `L` | yes or no | |

Ketch has a small tool on the PC that makes a table. (C64 BASE can make one on the C64 itself, and so can LibreOffice.) Our articles are in
`samples/tutorial/stock.csv`, a text file with a line for each article:

```
python3 tools/makedbf.py shop/stock.dbf "code C 6, name C 24, stock N 5, minimum N 5, price N 8 2, ordered D" samples/tutorial/stock.csv
```

A program on the C64 can make a table too, with `CREATE TABLE`: see `MANUAL.md`, chapter 7. Here we use the PC, because it can fill the table at once.

Without the last name you get an empty table. `python3 tools/makedbf.py shop/stock.dbf` shows what is in it.

**Now the first program that uses it.** Make `shop/stock.prg`:

```ketch
USE stock
? code, name, stock, price
SKIP
? code, name, stock, price
? LASTREC(), "articles"
```
```output
ANC01  Anchor 5 kg                       4         89.00
ROP08  Rope 8 mm, 50 m                  12         39.50
        12 articles
```

`USE` opens the table, at the first record. The names of the fields are now simply there, like variables. `SKIP` goes to the next record.
Start it, with the table on the disk as well:

```
python3 compiler/ketch.py shop/stock.prg -r shop/stock.dbf
```

**Mind this:** `-r` makes a *new* disk each time, with the table from your PC. What you entered in VICE on the old disk is gone then. That is handy while
you try things. When you want to keep it, copy the table back first (close VICE before that): `c1541 -attach build/stock.d64 -read stock.dbf shop/stock.dbf`.

---

## 4 A list

We want all articles, and a sign behind those of which there are too few. Going through a whole table always looks like this:

```ketch
LOCAL worth := 0.00
USE stock
DO WHILE .NOT. EOF()
   ? code, name, stock, minimum, IIF(stock < minimum, "  LOW", "")
   worth = worth + stock * price
   SKIP
ENDDO
?
? "All of it is worth", worth
```
```output
ANC01  Anchor 5 kg                       4          2
ROP08  Rope 8 mm, 50 m                  12         10
ROP12  Rope 12 mm, 50 m                  3          6   LOW
SHK05  Shackle 5 mm                     85         50
CLT01  Sail cloth per metre            140        100
CMP02  Compass                           1          3   LOW
FND03  Fender small                     18         12
FND05  Fender large                      7          8   LOW
PMP01  Bilge pump                        2          2
LGT04  Navigation light                  9          6
PNT07  Boat paint white 1 l              5         12   LOW
JKT03  Life jacket adult                11          8

All of it is worth       7072.70
```

What is new here?

- `LOCAL worth := 0.00` makes a variable with a first value.
- `DO WHILE ... ENDDO` repeats as long as the condition is true. `EOF()` is true when you have gone past the last record.
- `IIF(condition, this, that)` chooses one of two values.
- `SKIP`: **don't forget it**, or the program shows the anchor for ever. (If that happens, reset the C64.)

**In the order of the names:** an index does that. Put this behind `USE stock`:

```ketch
USE stock
INDEX ON UPPER(name) TO stkname
? name
SKIP
? name
```
```output
Anchor 5 kg
Bilge pump
```

An **index** is a small file that knows the order, as in a book. It also finds a name quickly, which we'll use in step 8. `UPPER()` makes capitals of it, so
that "anchor" and "Anchor" come together.

---

## 5 A menu

A program begins with a choice. Replace what is in `shop/stock.prg` by this:

```ketch
LOCAL choice := 1
USE stock
DO WHILE choice <> 0 .AND. choice <> 2
   CLEAR
   @ 2, 30 SAY "OUR SHOP"
   @ 6, 30 PROMPT "(S)how the stock   "
   @ 7, 30 PROMPT "(L)eave            "
   MENU TO choice
   IF choice = 1
      CLEAR
      GO TOP
      DO WHILE .NOT. EOF()
         ? code, name, stock
         SKIP
      ENDDO
      WAIT "Press a key"
   ENDIF
ENDDO
CLEAR
? "Goodbye."
```

- `@ 6, 30` is a place on the screen: line 6, column 30. The screen has 25 lines (0 to 24) and 80 columns (0 to 79).
- `PROMPT` puts a choice there, and `MENU TO` lets the user choose with the cursor keys and RETURN, or with one letter: the one in brackets, or else the first. The answer is 1 for the first
  choice, 2 for the second. RUN/STOP gives 0. The blanks behind the shorter text make the bar as wide everywhere.

---

## 6 The program in pieces

Soon this would become one long piece that nobody understands. So every choice of the menu gets a file of its own. This is our
main program in its final form. It is always in memory; the others are only loaded from the disk when they are chosen. That is how a big
program fits in a small computer.

`shop/stock.prg`:

```ketch
* file: stock.prg
* The stock of a small shop: the program of docs/TUTORIAL.md
LOCAL choice := 1
USE stock
IF FILE("stkname.64x")
   SET INDEX TO stkname
ELSE
   INDEX ON UPPER(name) TO stkname
ENDIF
DO WHILE choice <> 0 .AND. choice <> 5
   DO Title WITH "OUR SHOP"
   @ 6, 30 PROMPT "(S)how the stock   "
   @ 7, 30 PROMPT "(N)ew article      "
   @ 8, 30 PROMPT "(C)hange an article"
   @ 9, 30 PROMPT "(O)rder list       "
   @ 11, 30 PROMPT "(L)eave            "
   @ 14, 30 SAY LTRIM(STR(LASTREC())) + " articles"
   MENU TO choice
   DO CASE
   CASE choice = 1
      DO ShowStock
   CASE choice = 2
      DO NewArt
   CASE choice = 3
      DO ChangeArt
   CASE choice = 4
      DO OrderList
   ENDCASE
ENDDO
CLOSE DATABASES
CLEAR
? "Goodbye."
RETURN

* An empty screen with a heading
PROCEDURE Title(text)
   CLEAR
   @ 1, 2 TO 3, 77
   @ 2, 5 SAY text
RETURN
```

`DO ShowStock` is not in this file, so the compiler looks for `showstock.prg` next to it. `PROCEDURE Title` is a piece that all of them use:
that is why it stays here. `FILE()` looks if the index is there already; opening it is quicker than making it again.

`shop/showstock.prg`:

```ketch
* file: showstock.prg
* All articles, in the order of their names
PROCEDURE ShowStock
LOCAL worth := 0.00
DO Heading
GO TOP
DO WHILE .NOT. EOF()
   IF ROW() > 20
      ?
      WAIT "A key for more ..."
      DO Heading
   ENDIF
   ? code, name, stock, minimum, price, IIF(stock < minimum, "  LOW", "")
   worth = worth + stock * price
   SKIP
ENDDO
?
? "All of it is worth " + LTRIM(TRANSFORM(worth, "999,999.99"))
?
WAIT "Press a key"
RETURN

* The top of each page
PROCEDURE Heading
   DO Title WITH "THE STOCK"
   @ 5, 0 SAY "Code   Article                       Stock    Minimum         Price"
RETURN
```

- `ROW()` is the line where the cursor is: after line 20 we wait, and begin a new screen.
- `TRANSFORM(worth, "999,999.99")` shows an amount with a comma for the thousands. `LTRIM()` takes the blanks in front away.

The compiler finds all the files by itself: from now on it is always the same line. (Make the other three files first, or put a `*` in front of their
`DO` lines for now.)

```
python3 compiler/ketch.py shop/stock.prg -r shop/stock.dbf
```

It looks like this:

```screen 1
  ┌──────────────────────────────────────────────────────────────────────────┐
  |  OUR SHOP                                                                |
  └──────────────────────────────────────────────────────────────────────────┘


                              (S)how the stock
                              (N)ew article
                              (C)hange an article
                              (O)rder list

                              (L)eave


                              12 articles
```

```screen 2
  ┌──────────────────────────────────────────────────────────────────────────┐
  |  THE STOCK                                                               |
  └──────────────────────────────────────────────────────────────────────────┘

Code   Article                       Stock    Minimum         Price
ANC01  Anchor 5 kg                       4          2         89.00
PMP01  Bilge pump                        2          2        119.00
PNT07  Boat paint white 1 l              5         12         27.60   LOW
CMP02  Compass                           1          3        149.00   LOW
FND05  Fender large                      7          8         32.00   LOW
FND03  Fender small                     18         12         17.50
JKT03  Life jacket adult                11          8         79.90
LGT04  Navigation light                  9          6         45.80
ROP12  Rope 12 mm, 50 m                  3          6         64.95   LOW
ROP08  Rope 8 mm, 50 m                  12         10         39.50
CLT01  Sail cloth per metre            140        100         24.95
SHK05  Shackle 5 mm                     85         50          2.35

All of it is worth 7,072.70
Press a key
```

---

## 7 A form

A new article. `shop/newart.prg`:

```ketch
* file: newart.prg
* A new article
PROCEDURE NewArt
LOCAL c := SPACE(6), n := SPACE(24), s := 0, m := 0, p := 0.00
DO Title WITH "NEW ARTICLE"
@ 6, 10 SAY "Code   " GET c PICTURE "@!" VALID IsNew(c)
@ 8, 10 SAY "Name   " GET n VALID .NOT. EMPTY(n)
@ 10, 10 SAY "Stock  " GET s PICTURE "99999" RANGE 0,
@ 12, 10 SAY "Minimum" GET m PICTURE "99999" RANGE 0,
@ 14, 10 SAY "Price  " GET p PICTURE "9,999.99" RANGE 0.01,
READ
IF LASTKEY() = 27                       && RUN/STOP: forget it
   RETURN
ENDIF
APPEND BLANK
REPLACE code WITH c, name WITH n, stock WITH s, minimum WITH m, price WITH p
COMMIT
RETURN

* .T. if no article has this code yet
FUNCTION IsNew(c)
LOCAL found
IF EMPTY(c)
   RETURN .F.
ENDIF
LOCATE FOR code = c
found = FOUND()
@ 20, 10 SAY IIF(found, "There is an article with this code.", SPACE(40))
RETURN .NOT. found
```

- `GET` makes a field of a variable, on the screen. The first value decides how wide it is: `SPACE(6)` gives 6 characters.
- `READ` lets the user fill them all in. RETURN goes to the next field, cursor up to the one before, RUN/STOP leaves.
- `PICTURE "@!"` makes capitals of everything. `"99999"` takes only digits.
- `RANGE 0,` means: 0 or more. `VALID` is any condition; as long as it is false, the cursor stays in the field. Here it calls a **function of our own**, `IsNew()`, which
  looks in the table for this code.
- Only when everything is right we do `APPEND BLANK`, which adds an empty record, and `REPLACE`, which fills it.
- `COMMIT` writes it to the disk. After that, a power cut can't harm it.

**Remember:** `stock = 5` makes a variable. To change a *field* it is always `REPLACE stock WITH 5`.

```screen 3
  ┌──────────────────────────────────────────────────────────────────────────┐
  |  NEW ARTICLE                                                             |
  └──────────────────────────────────────────────────────────────────────────┘


          Code    ANC01

          Name

          Stock       0

          Minimum     0

          Price       0.00





          There is an article with this code.
```

---

## 8 Find and change

`shop/changeart.prg`:

```ketch
* file: changeart.prg
* Find an article by the first letters of its name, and change it
PROCEDURE ChangeArt
LOCAL n := SPACE(24)
DO Title WITH "CHANGE AN ARTICLE"
@ 5, 10 SAY "Name, or its first letters:" GET n
READ
IF EMPTY(n) .OR. LASTKEY() = 27
   RETURN
ENDIF
SEEK UPPER(TRIM(n))
IF .NOT. FOUND()
   @ 7, 10 SAY "Not found. "
   WAIT "Press a key"
   RETURN
ENDIF
@ 7, 10 SAY "Code     " + code
@ 9, 10 SAY "Name    " GET name VALID .NOT. EMPTY(name)
@ 11, 10 SAY "Stock   " GET stock PICTURE "99999" RANGE 0,
@ 13, 10 SAY "Minimum " GET minimum PICTURE "99999" RANGE 0,
@ 15, 10 SAY "Price   " GET price PICTURE "9,999.99" RANGE 0.01,
@ 17, 10 SAY "Ordered " GET ordered
READ
COMMIT
RETURN
```

- `SEEK` finds it in the index, with the first letters only: `buo` finds the buoy. The keys in our index are capitals, hence `UPPER()`; `TRIM()` takes the blanks at the
  end off, or it would look for a name with all those blanks.
- `FOUND()` tells whether it worked.
- These `GET`s work on the **fields themselves**, not on variables. What you type is in the record at once, and `COMMIT` saves it. That is short,
  and good for changing something.

---

## 9 The order list, on paper

Now the program earns its money: it tells what to buy. `shop/orderlist.prg`:

```ketch
* file: orderlist.prg
* What must be ordered: on the screen, and on paper or in a file if you want
PROCEDURE OrderList
LOCAL key
SET FILTER TO stock < minimum
DO Lines
?
? "Print this list (Y/N)?"
key = UPPER(CHR(INKEY(0)))
IF key = "Y"
   IF .NOT. ISPRINTER()
      SET PRINTER TO orders             && no printer: a text file, ORDERS.PRN
   ENDIF
   SET PRINT ON
   DO Lines
   SET PRINT OFF
   EJECT
   SET PRINTER TO
ENDIF
SET FILTER TO
RETURN

* The list itself: once for the screen, and once for the printer
PROCEDURE Lines
LOCAL n := 0, cost := 0.00, many
DO Title WITH "TO BE ORDERED"
?
? "Code   Article                       Order      Price       Cost  Ordered"
? REPLICATE("-", 76)
GO TOP
DO WHILE .NOT. EOF()
   many = minimum * 2 - stock           && so that we have twice the minimum again
   ? code, name, many, TRANSFORM(price, "999,999.99"), TRANSFORM(many * price, "999,999.99") + "  " + DTOC(ordered)
   n = n + 1
   cost = cost + many * price
   SKIP
ENDDO
? REPLICATE("-", 76)
? LTRIM(STR(n)) + " articles, together " + LTRIM(TRANSFORM(cost, "999,999.99"))
RETURN
```

- `SET FILTER TO` hides all records for which the condition isn't true. The loop is the same as before, but only sees the articles that are low.
- `SET PRINT ON`: everything `?` shows now goes to the printer as well. `EJECT` brings the page out.
- `ISPRINTER()` looks if there is a printer. If not, `SET PRINTER TO orders` makes a text file ORDERS.PRN on the disk, which you can read on the PC.

```screen 4
  ┌──────────────────────────────────────────────────────────────────────────┐
  |  TO BE ORDERED                                                           |
  └──────────────────────────────────────────────────────────────────────────┘
Code   Article                       Order      Price       Cost  Ordered
----------------------------------------------------------------------------
PNT07  Boat paint white 1 l             19      27.60     524.40  20/12/2026
BUO01  Buoy orange                       7      38.50     269.50
CMP02  Compass                           5     149.00     745.00  18/12/2026
FND05  Fender large                      9      32.00     288.00
ROP12  Rope 12 mm, 50 m                  9      64.95     584.55
----------------------------------------------------------------------------
5 articles, together 2,411.45

Print this list (Y/N)?
```

**That's it:** a real program in some 160 lines. All files are in `samples/tutorial` too, if you want to compare:

```
python3 compiler/ketch.py samples/tutorial/stock.prg -r samples/tutorial/stock.dbf
```

---

## 10 On a real C64

This is how it should go. Ketch has not been tried on a real C64 yet: [REALC64.md](REALC64.md) tells what we would love to know.

Everything is on one disk image, `build/stock.d64`. With an SD2IEC, a Pi1541 or a 1541 Ultimate you copy that file to the card. For a
real floppy, a ZoomFloppy or something like it writes the image to a disk. Then, on the C64:

```
LOAD"STOCK",8,1
RUN
```

- The program needs all files of the image: your `.KP` files, the `KETCH.` files, and the table.
- On a real 1541 loading takes a while: that drive is slow. JiffyDOS or a cartridge with a fast loader helps with loading the program.
- **Make copies of your data.** Copy the disk or the image now and then, as a business did in 1987.
- **Back to the PC:** copy STOCK.DBF from the disk (VICE's `c1541 -attach stock.d64 -read stock.dbf`), and open it with LibreOffice or Excel.

---

## 11 What now?

**Try these yourself:**

1. A choice "Sold": ask for a code and a number, and take it off the stock. Look at `changeart.prg`; `REPLACE stock WITH stock - sold` does it.
2. Put today's date in `ordered` when the list is printed: `REPLACE ALL ordered WITH today FOR stock < minimum`. The C64 doesn't know the date, so ask for it when the
   program starts.
3. Delete an article: `DELETE` marks it, `PACK` takes it out of the table.
4. A second table with your suppliers, and the field `supplier` in the stock.

**Read on:**

- `MANUAL.md` explains the whole language, chapter by chapter, with examples.
- `REFERENCE.md` has every statement and function in alphabetical order. Keep it next to you.
- [SAMPLES.md](SAMPLES.md) tells about all samples, and [CARGO.md](CARGO.md) how a game is made.
- `samples/customer.prg` is a bigger program: customers, orders with VAT, invoices, payments, totals with a chart.
- `samples/look.prg` shows and changes any table, whatever its fields are.

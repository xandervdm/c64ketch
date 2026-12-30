# C64 Ketch: the manual

The whole language, explained step by step, with examples. **Never programmed a database before? Begin with `TUTORIAL.md`**: there you make a real program in an evening.
`REFERENCE.md` has all the details of every statement and function. For those who know Clipper: `LANGUAGE.md` is a short list of what works and what differs.

Every example here is compiled by the tests, and those that show a result have been run.

**Contents:** [1 Your first program](#1-your-first-program) ·
[2 Values and variables](#2-values-and-variables) ·
[3 Choosing and repeating](#3-choosing-and-repeating) ·
[4 Procedures and functions](#4-procedures-and-functions) ·
[5 Arrays](#5-arrays) ·
[6 The screen](#6-the-screen) ·
[7 Tables](#7-tables) ·
[8 Finding and sorting](#8-finding-and-sorting) ·
[9 Many records at once](#9-many-records-at-once) ·
[10 More than one table](#10-more-than-one-table) ·
[11 Dates](#11-dates) ·
[12 Printing](#12-printing) ·
[13 Macros](#13-macros) ·
[14 Bigger programs](#14-bigger-programs) ·
[15 When something goes wrong](#15-when-something-goes-wrong) ·
[16 All statements](#16-all-statements) ·
[17 All functions](#17-all-functions)

---

## 1 Your first program

Write this in any text editor and save it as `first.prg`:

```ketch
* My first program
name = "world"
? "Hello,", name
? "Six times seven is", 6 * 7
```
```output
Hello, world
Six times seven is         42
```

Then, on the PC or Mac:

    python3 compiler/ketch.py first.prg         makes build/first.c64.prg

In the zip of a release the runtime is ready made. With the source from GitHub, type `./build.sh` once before that: it builds the runtime, and needs Oscar64.

Load `first.c64.prg` on the C64 (or drag it into VICE) and type RUN. If the program uses tables, let the compiler make a
disk with everything on it, which also has the tables you name:

    python3 compiler/ketch.py first.prg -d customer.dbf         makes build/first.d64

With `-r` instead of `-d`, VICE is started too. Both make a **new disk** each time: what was entered on the old one is gone. Copy the table back to the PC first if you
want to keep it: `c1541 -attach build/first.d64 -read customer.dbf customer.dbf`.

A new table is made with `python3 tools/makedbf.py customer.dbf "name C 20, balance N 10 2"`, or by a program on the C64: `CREATE TABLE`, chapter 7.

**The rules of writing**

- One statement on a line. A `;` at the end continues it on the next line.
- `*` at the beginning of a line makes it a comment; `&&` begins a comment behind a statement.
- Capitals or not makes no difference: `Total`, `TOTAL` and `total` are the same. We write statements in capitals and names in
  small letters, but you don't have to. (Between quotes it does matter.)
- Names have letters, digits and `_`, and count to 10 characters.
- Statements can be shortened to four letters: `REPL` for `REPLACE`.

`?` begins a new line and prints, with a blank between the values. `??` goes on on the same line. `?` alone gives an empty line.

---

## 2 Values and variables

There are four kinds of values:

| Kind | Examples | |
|---|---|---|
| text | `"Smith"`, `'say "hi"'`, `[it's]` | at most 255 characters |
| number | `12`, `-3.50` | exact, with at most 6 decimals |
| date | `CTOD("25/12/2026")` | chapter 11 |
| logical | `.T.` (true), `.F.` (false) | |

A variable exists from the moment you give it a value. It can get a value of another kind later.

```ketch
price = 24.95
count = 12
STORE 0 TO a, b, c
? "Together", count * price
price = "too much"
? price
```
```output
Together        299.40
too much
```

**Numbers are exact.** `0.1 + 0.2` is 0.3 here, and an amount of money is always right to the cent. The limit is about 2,147,000,000 without
decimals, or 21,474,836.47 with two of them. Division keeps up to 6 decimals and shows 2.

**Calculating:** `+ - * /`, `%` for the remainder, and `( )`. `+` also joins texts, and adds days to a date.

**Comparing:** `=  <>  <  >  <=  >=`, and `$`: "is this text in that one?" The answer is `.T.` or `.F.`

```ketch
? 7 / 2, 7 % 2, (1 + 2) * 3
? "Smith" = "Sm", "Smith" == "Sm", "mit" $ "Smith"
? 3 > 2 .AND. .NOT. 5 > 6
? ROUND(19.99 * 0.21, 2)
```
```output
         3.50          1          9
.T. .F. .T.
.T.
         4.20
```

**Mind the `=` between texts:** it only looks at as many characters as the text on the right has, so `"Smith" = "Sm"` is true. That is
handy for searching. `==` is true only when both are the same. (`SET EXACT ON` makes `=` strict too; it then ignores blanks at the end.)

---

## 3 Choosing and repeating

```ketch
age = 17
IF age >= 18
   ? "Welcome"
ELSEIF age = 17
   ? "Next year"
ELSE
   ? "Sorry"
ENDIF
```
```output
Next year
```

With many possibilities `DO CASE` is easier to read. The first case that is true is done, and no other:

```ketch
weight = 480
DO CASE
CASE weight <= 100
   post = 1.10
CASE weight <= 500
   post = 3.30
OTHERWISE
   post = 7.45
ENDCASE
? "Postage", post
```
```output
Postage          3.30
```

`IIF(condition, this, that)` chooses in the middle of a line: `? IIF(paid, "paid", "open")`.

**Counting** with `FOR`, and **as long as** something is true with `DO WHILE`:

```ketch
FOR i = 1 TO 3
   ?? i * i
NEXT
FOR i = 10 TO 0 STEP -5
   ?? i
NEXT
money = 1000.00
years = 0
DO WHILE money < 1200
   money = ROUND(money * 1.05, 2)
   years = years + 1
ENDDO
? "After", LTRIM(STR(years)), "years:", money
```
```output
         1         4         9        10         5         0
After 4 years:       1215.51
```

In both, `EXIT` leaves the loop and `LOOP` goes on with the next round.

---

## 4 Procedures and functions

A **procedure** is a piece of program with a name. A **function** is one that gives a value back. Both come after the main program.

```ketch
DO Line WITH "Rope", 2, 39.50
DO Line WITH "Anchor", 1, 189.00
? "With VAT", Vat(39.50)

PROCEDURE Line(what, count, price)
   ? PadRight(what, 12) + STR(count * price, 8, 2)
RETURN

FUNCTION Vat(amount)
RETURN ROUND(amount * 1.21, 2)

FUNCTION PadRight(text, width)
RETURN LEFT(text + SPACE(width), width)
```
```output
Rope           79.00
Anchor        189.00
With VAT         47.80
```

**Which variables can it see?** That is important in bigger programs.

- `LOCAL` variables, and the parameters in `( )`, belong to this procedure alone. Nobody else can see or change them. Use them wherever you can.
- A variable that isn't declared, or is declared `PRIVATE`, can also be seen and changed by the procedures that this one calls.
- `PUBLIC` variables can be seen everywhere, until the program ends. Use them for the few things that everybody needs.
- A `STATIC` variable is as private as a `LOCAL`, but keeps its value between two calls.

```ketch
PUBLIC firm
LOCAL i
firm = "Ketch & Co"
FOR i = 1 TO 3
   ? Ticket()
NEXT

FUNCTION Ticket
   STATIC n := 100
   LOCAL i := 7                 && another i than that of the main program
   n = n + 1
RETURN firm + " no." + STR(n, 4)
```
```output
Ketch & Co no. 101
Ketch & Co no. 102
Ketch & Co no. 103
```

`:=` gives the first value in the same line as the declaration. Declare variables at the top of the procedure.

**Changing a variable of the caller.** `DO Swap WITH a, b` hands over the variables themselves, so `Swap` can change them. A function gets
a copy, unless you write `@`: `ok = Read_it(@amount)`. Between extra brackets, `WITH (a)`, a procedure gets a copy too.

**A function can call itself** (recursion). Every call has its own parameters and `LOCAL`s:

```ketch
? Factorial(5), Factorial(10)

FUNCTION Factorial(n)
IF n <= 1
   RETURN 1
ENDIF
RETURN n * Factorial(n - 1)
```
```output
       120    3628800
```

At most 32 calls can be going on at once. Fewer with many parameters and `LOCAL`s, because all calls share 48 places: with one parameter and three `LOCAL`s it stops after 16. The message is
then "too many calls". What can go deeper needs a loop.

`ketch.py -w` tells which procedures change a variable that they haven't declared: often a forgotten `LOCAL`.

---

## 5 Arrays

An array is a row of variables with one name and a number: the number goes between `[ ]`, and begins with 1.

```ketch
DECLARE price[3]
price[1] = 24.95
price[2] = 39.50
price[3] = price[1] + price[2]
total = 0
FOR i = 1 TO LEN(price)
   total = total + price[i]
NEXT
? LEN(price), "prices, together", total
```
```output
         3 prices, together        128.90
```

- `DECLARE` makes an array that the procedures it calls can see too. `LOCAL a[12]`, `STATIC a[12]` and `PUBLIC a[12]` work like other variables of that kind.
- The elements have no value at first. Give them one before you use them.
- Every element can be another kind of value: a text, a number, a date or a logical.
- A number that isn't there stops the program with "no such element".
- An element can be used wherever a value can, in `STORE`, `SUM`, `AVERAGE` and `COUNT ... TO`, and in a `GET`: `@ 5, 10 GET price[i]`.
- A procedure or function that gets an array works with the array itself, and can change it. An element is passed as a copy.
- **Not too big:** an element takes the place of one variable, and all variables and elements together can be 207. So 12 months or 30 countries are
  fine; a list of all customers belongs in a table.

**Totals in one go.** Going through a table once and adding every record to the right total is much faster than one `SUM` for each. Here for the countries, whose
names we find on the way:

```ketch
DECLARE land[30], owes[30]
n = 0
USE customer
DO WHILE .NOT. EOF()
   IF balance > 0
      k = ASCAN(land, country, 1, n)
      IF k = 0                          && a new country
         n = n + 1
         k = n
         land[k] = country
         owes[k] = 0
      ENDIF
      owes[k] = owes[k] + balance
   ENDIF
   SKIP
ENDDO
FOR k = 1 TO 5
   ? land[k], owes[k]
NEXT
? "and", LTRIM(STR(n - 5)), "more"
```
```output
New Zealand       38555.70
Canada              374.00
Germany           10300.25
Japan              4420.00
Ireland            1060.40
and 17 more
```

**Functions for arrays:** `ASORT(a)` puts the elements in order, `ASCAN(a, value)` finds one and gives its number or 0, `AFILL(a, value)` fills them all,
`ACOPY(from, to)` copies, `ADEL(a, n)` takes one out and `AINS(a, n)` makes room for one. For the last two the array stays as long as it was: the last element
is empty, or lost.

```ketch
DECLARE name[4]
name[1] = "Smith"
name[2] = "Dubois"
name[3] = "Miller"
name[4] = "Adams"
ASORT(name)
? name[1], name[2], name[3], name[4]
? ASCAN(name, "Smi")
```
```output
Adams Dubois Miller Smith
         4
```

---

## 6 The screen

The screen has 25 lines (0 to 24) of 80 characters (0 to 79). `@ line, column` tells where.

```ketch
CLEAR
@ 2, 10 TO 12, 69 DOUBLE                && a box
@ 2, 14 SAY " INVOICE "
@ 5, 14 SAY 1234.5 PICTURE "9,999.99"
@ 20, 0 CLEAR                           && from here to the bottom
WAIT "Press a key"
```

**A form** has fields that the user can fill in. `GET` puts a variable on the screen, `READ` lets the user go through them:

```ketch
LOCAL name := SPACE(20), code := "    ", amount := 0.00, date := CTOD("25/12/2026")
CLEAR
@ 4, 10 SAY "Name  " GET name VALID .NOT. EMPTY(name)
@ 5, 10 SAY "Code  " GET code PICTURE "!!99"
@ 6, 10 SAY "Amount" GET amount PICTURE "9,999.99" RANGE 0, 5000
@ 7, 10 SAY "Date  " GET date
READ
IF LASTKEY() <> 27                      && 27: the user left with RUN/STOP
   ? "Thank you,", name
ENDIF
```

- The variable must have a value first, which decides the kind and the width: `SPACE(20)` gives a field of 20 characters.
- `PICTURE` tells what may be typed, and how it looks. `9` is a digit, `!` a capital, `A` a letter, `X` anything. A number needs all its places:
  `"9,999.99"`. `"@!"` makes all of it capitals. The full list is in `LANGUAGE.md`.
- `RANGE low, high` gives the limits; one of them can be left out: `RANGE 0,`.
- `VALID` is a condition, or a function of your own. As long as it gives `.F.` the cursor stays in the field. Such a function can also show a message, or look something up.

| Key | |
|---|---|
| RETURN, cursor down | next field; after the last one `READ` ends |
| cursor up | the field before |
| SHIFT + RETURN | done, from any field |
| RUN/STOP | leave, without the change in this field |
| INST/DEL | take out the character to the left; with SHIFT: make room |
| SHIFT + CLR/HOME | clear the field |

**A menu.** The user chooses with the cursor keys and RETURN, or with a letter: the one in brackets, or else the first of the text:

```ketch
LOCAL choice := 1
DO WHILE choice <> 0 .AND. choice <> 3
   CLEAR
   @ 5, 30 PROMPT "(N)ew "
   @ 6, 30 PROMPT "(L)ist"
   @ 7, 30 PROMPT "(S)top"
   MENU TO choice                       && 1, 2 or 3; 0 with RUN/STOP
   DO CASE
   CASE choice = 1
      ? "Something new"
   CASE choice = 2
      ? "A list"
   ENDCASE
   WAIT
ENDDO
```

**A longer list** comes from an array. `ACHOICE()` shows it in a part of the screen, and gives the number of the element that the user chose:

```ketch
LOCAL names[40], n := ADIR("*.DBF", names)
@ 4, 4 TO 11, 21
n = ACHOICE(5, 5, 10, 20, names)        && 0 with RUN/STOP
IF n > 0
   ? "You chose", names[n]
ENDIF
```

The list may be longer than its place on the screen: `+` and `-` turn the page. A letter goes to the next element that begins with it.

**One key.** `INKEY(0)` waits for a key and gives its number, `INKEY(5)` waits at most 5 seconds, `INKEY()` doesn't wait. `UPPER(CHR(INKEY(0)))` is
the letter. The function `Ask()` in `samples/customer.prg` shows how to use that for a question.

`WAIT "Again (Y/N)?" TO answer` asks for one key and puts it in a variable. `ACCEPT "Name: " TO name` asks for a line.

**A key that always works.** With `SET KEY` a key calls a procedure, whatever the user is doing in a form, a menu or a `WAIT`. F1 for help, for example (F1 is 28,
F2 is -1, F3 is -2 ... F8 is -7):

```ketch
PRIVATE city, country
city = SPACE(15)
country = SPACE(15)
SET KEY 28 TO Help
SET KEY -1 TO Fill
@ 5, 5 SAY "City   " GET city
@ 6, 5 SAY "Country" GET country
READ
IF UPDATED()
   ? "Something was typed"
ENDIF

PROCEDURE Help
PARAMETERS program, line, field         && the first two are empty; field is the name behind GET
@ 23, 5 CLEAR
DO CASE
CASE field = "CITY"
   @ 23, 5 SAY "The city, without the postcode"
CASE field = "COUNTRY"
   @ 23, 5 SAY "In English, please. F2: Netherlands"
ENDCASE
RETURN

PROCEDURE Fill                          && what it changes is in the form at once
IF READVAR() = "COUNTRY"
   country = "Netherlands    "
ENDIF
RETURN
```

- `SET KEY 28 TO` switches it off again. For F1 the `SET KEY` can be left out: a `PROCEDURE Help` with three parameters is called by it from the start.
- The procedure must not have a `READ` or a menu of its own while the user is in one: that would end the first.
- `KEYBOARD "Smith" + CHR(13)` presses keys as if the user did it. Handy for a demonstration, or in a procedure of `SET KEY`: `KEYBOARD CHR(13)` goes on to the next field.
- `SET CURSOR OFF` hides the cursor in a form.

**Colours and sound.** `SET COLOR TO W+/B` is white on blue, `R+/B` light red on blue: the letters are those of Clipper, and `+` makes a colour lighter. The list is in the
[reference](REFERENCE.md). `TONE(440, 9)` is a sound of half a second.

```ketch
SET COLOR TO R+/B
@ 10, 10 SAY "This customer has not paid"
SET COLOR TO                            && white on blue again
TONE(200, 4)
```

The C64 has one pair of colours for every two characters, so begin a coloured text at an even column.

**Games and drawings.** Lines, sprites, joystick and sounds are in the chapter [Graphics and sound](REFERENCE.md#graphics-and-sound) of the reference, with a small game as an example.

**Chance.** `RANDOM(6)` is a throw of a die: 1 to 6. `samples/guess.prg` is a small game with it.

---

## 7 Tables

A table is a file with records that all have the same fields. Ketch uses the `.DBF` files of dBASE: make them with Ketch itself (`CREATE TABLE`, below), C64 BASE, dBASE, FoxPro,
LibreOffice or Python. The examples use `samples/customer.dbf`, with 40 customers.

```ketch
USE customer
? LASTREC(), "customers"
? lastname, city, balance               && the first one
SKIP
? lastname, city, balance               && the next one
GO 10
? RECNO(), TRIM(lastname) + ", " + city
CLOSE DATABASES
```
```output
        40 customers
Smith            Auckland             1250.50
Tremblay         Montreal              310.00
        10 Dubois, Lyon
```

One record is the **current** one. The names of its fields can be used like variables. A text field always has its full width; `TRIM()` takes
the blanks at the end away.

**Going through all of them** is the most used loop of all:

```ketch
LOCAL total := 0
USE customer
DO WHILE .NOT. EOF()                    && EOF: past the last record
   IF country = "Ireland"
      ? lastname, city, balance
      total = total + balance
   ENDIF
   SKIP
ENDDO
? "Together", total
```
```output
O'Brien          Dublin                785.40
Murphy           Cork                  275.00
Together       1060.40
```

**Changing** the current record: `REPLACE`. Mind that `city = "Cork"` makes a variable; only `REPLACE` changes the field.

```ketch
USE customer
GO 5
REPLACE city WITH "Kobe", balance WITH balance + 100
APPEND BLANK                            && a new record at the end, which is now the current one
REPLACE lastname WITH "Zeilstra", since WITH CTOD("25/12/2026"), active WITH .T.
COMMIT                                  && now it is on the disk
? LASTREC(), lastname, since
```
```output
        41 Zeilstra         25/12/2026
```

- Changes are kept in memory until `COMMIT`, `CLOSE`, or the end of the program (also after an error in it). Use `COMMIT` when a record is
  complete: whoever switches the C64 off before that loses the change.
- A `GET` on a field works on the record itself: `@ 5, 10 GET city`, then `READ` and `COMMIT`.
- `DELETE` only marks a record. `RECALL` takes the mark off, `DELETED()` tells whether it is there, and `SET DELETED ON` hides marked records.
  `PACK` takes them out for good; that writes the whole file again.

**Making a table.** `CREATE TABLE` makes a new one on the disk and opens it. Put it at the start of your program, and the user only needs the program disk:

```ketch
IF .NOT. FILE("boats.dbf")
   CREATE TABLE boats (name C(20), length N(6, 2), built D, sold L)
ENDIF
USE boats
APPEND BLANK
REPLACE name WITH "Aeolus", length WITH 9.5
? TRIM(name), length, sold, FCOUNT()
```
```output
Aeolus          9.50 .F.          4
```

`C(20)` is a text of 20 characters, `N(6, 2)` a number of 6 places with 2 decimals (the point counts too), `D` a date and `L` yes or no. A new table never replaces one
that is there: then the program stops with "FILE EXISTS".

**Copying and adding.** `COPY TO` makes a new table with all records, or some of them; `APPEND FROM` adds the records of another table. Fields with the same name go together:

```ketch
USE customer
COPY TO irish FIELDS lastname, city FOR country = "Ireland"
USE irish
? LASTREC(), FCOUNT()
APPEND FROM customer FOR city = "Lyon"
GO BOTTOM
? LASTREC(), lastname, city
```
```output
         2          2
         3 Dubois           Lyon
```

- A backup: `COPY FILE customer.dbf TO backup.dbf`. Is there an old one? `ERASE backup.dbf` first; that is no error if it isn't there.
- `ZAP` empties a table. It doesn't ask!
- **Other fields in an existing table?** Rename the old one, make the new one, and get the records back: `RENAME boats.dbf TO old.dbf`, `CREATE TABLE boats (...)`,
  `APPEND FROM old`, `ERASE old.dbf`. Check that all is well before the last one.
- `ADIR("*.DBF")` tells how many tables are on the disk, and `ADIR("*.DBF", names)` puts their names in an array. `samples/look.prg` uses that.

**The whole table as a list.** `DBEDIT()` shows the records on the screen, and the user goes through them with the cursor keys, `+` and `-`, CLR/HOME and SHIFT + CLR/HOME. RETURN and
RUN/STOP leave it, and then the table is at that record:

```ketch
USE customer
DBEDIT(3, 0, 22, 79)
? lastname, city
```

With an array you choose the columns; a field of another table can be one of them (chapter 10). With a function of your own the user can also change something in the list: see
`DBEDIT()` in the [reference](REFERENCE.md).

- `ACHOICE()`, `DBEDIT()` and `AFIELDS()` are written in Ketch themselves (`compiler/library`). The compiler adds them to your program as files on the disk, like `myprog-ac.kp`: they are
  loaded when they are used. `DBEDIT()` needs some 2 KB of free memory.
- On a 1541 a page of `DBEDIT()` can take ten seconds or more, if the table is too big to stay in memory: the drive is slow.

---

## 8 Finding and sorting

An **index** puts the records in the order of a field, and finds one quickly. It is a file of its own (`.64X`).

```ketch
USE customer
INDEX ON UPPER(lastname) TO custname
? TRIM(lastname)                        && the first in the alphabet
SEEK "SMI"
IF FOUND()
   ? TRIM(firstname), TRIM(lastname), "from", city
ELSE
   ? "Not found"
ENDIF
```
```output
Adams
John Smith from Auckland
```

- A text field needs `UPPER()`. The keys are then capitals, so look for capitals too: `SEEK UPPER(name)`. The first letters are enough.
- Number and date fields can have an index as well: `INDEX ON balance TO custbal`.
- `INDEX ON` reads the whole table. Next time, open the index instead of making it again:

```ketch
USE customer
IF FILE("custname.64x")
   SET INDEX TO custname
ELSE
   INDEX ON UPPER(lastname) TO custname
ENDIF
```

- While it is open, the index follows all changes. If you changed the table without it, make it again with `REINDEX`.
- `SET ORDER TO 0` goes back to the order of the file, `SET ORDER TO 1` to that of the index. For a loop over everything in a big table, the order of the
  file is much faster.
- `SET SOFTSEEK ON`: a `SEEK` that finds nothing stops at the next one in the order.

**Without an index**, `LOCATE` looks at one record after another, for any condition:

```ketch
USE customer
LOCATE FOR country = "Canada" .AND. balance > 0
DO WHILE FOUND()
   ? lastname, city, balance
   CONTINUE                             && the next one that fits
ENDDO
```
```output
Tremblay         Montreal              310.00
Williams         Toronto                64.00
```

**Only some of the records:** after `SET FILTER TO balance > 5000`, `GO TOP`, `SKIP` and `SEEK` pass over the others. `SET FILTER TO` ends it.

---

## 9 Many records at once

These work on all records, without a loop:

```ketch
USE customer
COUNT TO n FOR country = "New Zealand"
SUM balance TO total FOR country = "New Zealand"
AVERAGE balance TO mean
? n, total, mean
REPLACE ALL balance WITH 0 FOR balance < 100
COUNT TO n FOR balance = 0
? n
```
```output
        10      38555.70       3078.95
         2
```

Which records? Put one or more of these behind the command:

| | |
|---|---|
| `ALL` | all of them |
| `NEXT 10` | 10, from the current one on |
| `REST` | from the current one to the end |
| `RECORD 7` | only that one |
| `FOR condition` | those for which it is true |
| `WHILE condition` | from the current one on, until it isn't true any more |

`COUNT`, `SUM` and `AVERAGE` take all records if you say nothing; **`REPLACE`, `DELETE` and `RECALL` only the current one.**

`WHILE` with an index is a quick way to one group: `SEEK "SMITH"`, then `SUM balance TO x WHILE lastname = "Smith"`.

**More totals in one go** is faster than one after another, because the disk is read once:

```ketch
USE customer
SUM 1, balance, IIF(balance > 5000, 1, 0) TO n, total, big
? n, total, big
```
```output
        40     123158.14          9
```

---

## 10 More than one table

Every open table has its own **work area**, 1 to 6. `SELECT` tells which one you work with.

```ketch
SELECT 1
USE customer
INDEX ON UPPER(lastname) TO custname
SELECT 2
USE orders
DO WHILE .NOT. EOF()
   IF .NOT. paid .AND. amount > 800
      SELECT customer                   && by name is easier than by number
      SEEK UPPER(orders->name)
      ? orders->number, customer->lastname, customer->city, orders->amount
      SELECT orders
   ENDIF
   SKIP
ENDDO
```
```output
      2008 Tremblay         Montreal              814.92
      2017 Smith            Auckland              893.58
```

- `customer->city` is a field of another table: of the record that is current *there*. `SELECT` isn't needed for that.
- `REPLACE customer->balance WITH 0` works as well.
- `USE orders ALIAS o` gives it another name: `o->amount`.
- `M->name` is the variable, if a field has the same name.
- `SELECT 0` goes to an area that is free.
- Every table has its own index, filter and current record.

**Tables that belong together.** With `SET RELATION` the other table follows by itself: for each order you have its customer, without `SELECT` and `SEEK`. The example above, once more:

```ketch
SELECT 1
USE customer
INDEX ON UPPER(lastname) TO custname
SELECT 2
USE orders
SET RELATION TO UPPER(name) INTO customer
DO WHILE .NOT. EOF()
   IF .NOT. paid .AND. amount > 800
      ? number, customer->lastname, customer->city, amount
   ENDIF
   SKIP
ENDDO
COUNT TO n FOR customer->country = "Ireland"
? n, "orders from Ireland"
```
```output
      2008 Tremblay         Montreal              814.92
      2017 Smith            Auckland              893.58
         5 orders from Ireland
```

- Read it as: take `UPPER(name)` of this record, and look for it in the index of `customer`. If nothing is found, the fields of `customer` are empty.
- Without an index the value must be a number: that of the record.
- The other table only moves when you use it, so a relation costs nothing in a loop that doesn't.
- A table can lead more than one other: `SET RELATION TO UPPER(name) INTO customer, code INTO articles`. And the other one can lead a third.
- `SET RELATION TO` ends it, and so does closing one of the two.

**Memory is the limit.** An open table takes about 2 KB with its index, and one with more than 200 records about 2.5 KB. In practice, with an index each, that is **three small tables, or two
bigger ones and a small one, at the same time**. When memory gets short, Ketch makes the tables use less by itself; then they are slower on a 1541. Close a table (`USE`) when you don't
need it for a while. A program can have as many tables on the disk as you like.

---

## 11 Dates

`CTOD("25/12/2026")` makes a date from a text, `DTOC()` a text from a date. Dates can be compared, and you can calculate with them:

```ketch
day = CTOD("25/12/2026")
due = day + 30
? "Pay before", due
? "Days in between:", due - day
? YEAR(due), MONTH(due), DAY(due)
? "Day of the week:", DOW(day), SUBSTR("SunMonTueWedThuFriSat", DOW(day) * 3 - 2, 3)
IF due < CTOD("01/02/2027")
   ? "Still in January"
ENDIF
```
```output
Pay before 24/01/2027
Days in between:         30
      2027          1         24
Day of the week:          6 Fri
Still in January
```

- `date + number` and `date - number` give a date, `date - date` the number of days between. Months and leap years are taken care of. At most 32,767 days at a time.
- **The last day of a month:** the first of the next month, minus 1.
- `SET DATE AMERICAN` makes it MM/DD/YYYY, `SET DATE ANSI` YYYY-MM-DD. `BRITISH` (DD/MM/YYYY) is what you get at the start.
- A date that can't exist, such as `CTOD("31/02/2026")`, becomes an empty one: `EMPTY(day)` is then `.T.`. Calculating with an empty date gives an empty date, or 0 days.
- For the order of dates as text, `DTOS()` gives `"20261225"`.
- **A C64 doesn't know what day it is.** Ask for it when the program starts, as `samples/customer.prg` does.

---

## 12 Printing

There are two ways, and both also work without a printer (see below).

**Line after line**, for lists. After `SET PRINT ON` everything that `?` and `??` show is printed too:

```ketch
USE customer
SET CONSOLE OFF                         && not on the screen as well
SET PRINT ON
? "CUSTOMERS IN CANADA"
? REPLICATE("-", 50)
DO WHILE .NOT. EOF()
   IF PROW() > 58                       && the page is nearly full
      EJECT
   ENDIF
   IF country = "Canada"
      ? lastname, city, balance
   ENDIF
   SKIP
ENDDO
SET PRINT OFF
SET CONSOLE ON
EJECT                                   && the last page comes out
```

**Every text in its place**, for invoices and forms. After `SET DEVICE TO PRINT`, `@ line, column SAY` prints on the page instead of the screen:

```ketch
SET DEVICE TO PRINT
@ 4, 8 SAY "INVOICE"
@ 4, 50 SAY CTOD("25/12/2026")
@ 10, 8 SAY "Sail cloth"
@ 10, 50 SAY 299.40 PICTURE "9,999.99"
SET DEVICE TO SCREEN
EJECT
```

- Lines go from 0 to 65 on a page, columns from 0 to 79 on most printers. Going back in a line is fine. Going back to a line above begins a new page.
- `PROW()` and `PCOL()` tell where you are on the page. `EJECT` goes to the next page, and back to line 0.
- `?` starts a new line first, so the last line only comes out with the next `?`, an `EJECT`, `SET PRINTER TO`, or the end of the program.
- `ISPRINTER()` tells whether there is a printer. Without one, printing stops the program with "no printer".

**In a file instead.** `SET PRINTER TO list` puts all that is printed in the file LIST.PRN on the disk, and `SET PRINTER TO` alone closes it and goes back to
the printer. It is a normal text file for a PC or Mac. One with the same name is replaced.

```ketch
SET PRINTER TO list
SET PRINT ON
? "Hello, file"
SET PRINT OFF
SET PRINTER TO
```

**Which printers?** Ketch prints to device 4, the way Commodore printers understand; `SET PRINTER TO LPT2` is device 5. Interfaces that connect other printers to a C64 work like
that too, and so do the 1541 Ultimate and VICE. Letters with accents lose them on the printer (ü becomes u), but not in a file.
A page has 66 lines, the usual American length. `CHR()` below 32 goes to the printer as it is, for the codes in its manual.

In VICE, `./build.sh run customer print` puts what is printed in `build/printer.txt`. VICE writes it when it ends.

`samples/invoice.prg`, `printdue.prg` and `printto.prg` show an invoice, a list with page numbers, and the choice between printer and file.

---

## 13 Macros

Sometimes a program doesn't know beforehand which field it will use: the user chooses, or the same screen must work for any table. Then the *name* can
be in a variable, with `&` in front:

```ketch
USE customer
f = "city"
? &f
f = "balance"
? &f, &f * 2
REPLACE &f WITH 100
? balance
```
```output
Auckland
      1250.50       2501.00
       100.00
```

`&f` means: the field or variable whose name is in f. It can be used in a value, in `REPLACE`, `STORE`, `INDEX ON`, `GET`, `SET FILTER`, and before `=`. In a text it is replaced by what is in f: `"The town is &f"`.

With three functions a program finds out by itself what is in a table: `FCOUNT()` is the number of fields, `FIELD(n)` the name of one, and `TYPE()` its kind:

```ketch
USE orders
FOR i = 1 TO FCOUNT()
   f = FIELD(i)
   ? f, TYPE(f), &f
NEXT
```
```output
NUMBER N       2001
NAME C O'Brien
DAY D 24/01/2026
AMOUNT N        474.93
PAID L .F.
```

`samples/look.prg` does just that: it shows and changes any table, in some 100 lines.

**A condition that the user types.** In a value, a `FOR` or `SET FILTER TO` there can be more in the variable than a name: a whole condition or calculation. It is translated on the C64, so first ask `TYPE()` if it is right:

```ketch
USE customer
f = "balance > 100 .AND. country = 'Canada'"
IF TYPE(f) = "L"
   SET FILTER TO &f
   GO TOP
   ? lastname
ELSE
   ? "That is no condition"
ENDIF
```
```output
Tremblay
```

The first time a text is used that takes a second (and on a stock 1541 ten more, for loading the translator), after that 0.02 seconds. (O)nly in DBU works like this. The [reference](REFERENCE.md#macros) tells what is possible in such a text.

- In `GET`, `REPLACE &f` and before `=` only a **name** can be in the variable.
- `&f.1` is the name in f with a 1 behind it, and `&f[2]` an element, if the name is that of an array.
- A macro is slower than the name itself. In a loop over a big table, choose with `DO CASE` instead.
- For the name of a file you don't need one: `USE (file)`.
- `price1`, `price2`, `price3`? Use an array (chapter 5).

---

## 14 Bigger programs

Put a procedure in a file of its own, and it is only loaded when it is called. `invoice.prg`:

```ketch
* file: invoice.prg
PROCEDURE Invoice(number)
   ? "Invoice", number
RETURN
```

The main program needs nothing special:

```ketch
FOR i = 1 TO 2
   DO Invoice WITH 2000 + i
NEXT
```
```output
Invoice       2001
Invoice       2002
```

- The compiler finds the file next to the main program, and makes `invoice.kp`, which must be on the same disk. So must the `.kl` file: it has the line
  numbers for messages. The option `-d` sees to all of that.
- Loaded code stays in memory as long as there is room. The second call is then quick.
- **What goes where?** Keep the menu and small functions that everybody uses in the main file. Put every form, list and report in a file of its own. A file
  should not be bigger than about 1 KB of p-code; the compiler tells how big they are.
- `SET PROCEDURE TO tools` adds the procedures of `tools.prg` to the main program, always in memory.

**One program starts another.** `RUN` ends this program and starts another one from the same disk, with an empty memory. So a big system can be a few programs with a menu in front:

```ketch
CLEAR
@ 6, 30 PROMPT "(C)ustomers"
@ 7, 30 PROMPT "(S)tock    "
MENU TO choice
DO CASE
CASE choice = 1
   RUN customer WITH "menu"
CASE choice = 2
   RUN stock WITH "menu"
ENDCASE
```

- `RUN` doesn't come back by itself. The text behind `WITH` is for the other program, which begins with `PARAMETERS back`: at its end it does `RUN (back)`. The menu then starts from the beginning.
- Tables are saved and closed, and variables are gone. What the other program must know goes along as text, or in a table.
- More than one value? Put them in the one text, with a character between them that isn't in the values. This function takes them apart again; `RUN invoice WITH "menu;" + LTRIM(STR(number))`:

```ketch
PRIVATE all
all = "menu;2005"                       && this is what PARAMETERS all gets
back = Part(all, 1)
number = VAL(Part(all, 2))
? back, number, "[" + Part(all, 3) + "]"

FUNCTION Part(text, n)
LOCAL i
text = text + ";"
FOR i = 2 TO n
   text = SUBSTR(text, AT(";", text) + 1)
NEXT
RETURN LEFT(text, AT(";", text) - 1)
```
```output
menu       2005 []
```

- Only the program itself is loaded, a few KB, because the runtime is in memory already.
- Put the programs behind `-d` too: `python3 compiler/ketch.py menu.prg -d customer.prg stock.prg customer.dbf`. If two of them have a procedure with the same name in a file, the compiler gives
  one of those files another name on the disk. That only works if you compile them together.
- `samples/menu.prg` is an example, with `guess.prg`, `look.prg` and DBU: `./build.sh run menu`.

**How big can it be?** What is on the disk hardly counts: a test with 2,500 lines in 92 files ran with two tables open. The limits are 100 files and 64 KB of p-code
for all together, some 4,000 lines.

**Memory.** The compiler ends with `... free for texts`. Tables, indexes, loaded files and texts share that. With one table 3,000 bytes is
comfortable, with two 5,000. (A program with only a menu begins with about 7,000.)

**Speed.** The disk is what takes time, not the calculating. So:

- read a table once and not three times (chapter 9);
- in the order of the file if the order doesn't matter: `SET ORDER TO 0`;
- open an index with `SET INDEX TO`, rather than making it again;
- open all tables first, and the indexes after that: the C64 then loads each part of the runtime once;
- show a message when something takes more than a few seconds.

**A complete example** is `samples/customer.prg`, with fifteen more files: customers and their orders, a form with checks, finding and browsing, a new order with VAT
and a day to pay, payments, a list of orders that are too late, invoices and lists on paper, totals, a chart of the months, and housekeeping.


**DBU: a program for all your tables.** Clipper came with a program to look at tables and change them. Ketch has one of its own, written in Ketch: `samples/dbu`. `./build.sh run dbu` starts it.
Your own tables go on its disk with `python3 compiler/ketch.py samples/dbu/dbu.prg -d mytable.dbf`. (That makes a new `build/dbu.d64`.)

- **The menu** opens a table, makes a new one, changes the fields of one, and copies, renames or erases files.
- **The list** shows the records. RETURN changes the field under the bar, and these letters do more:

| Key | |
|---|---|
| E, A | the whole record on the screen; a new record |
| D | mark the record as deleted, or take that back |
| F, N | find a value in this column (a text can be anywhere in the field), and the next one |
| G | go to a record by its number |
| O | only the records that have something in this column; once more: all |
| I | the order: make an index on this column, open one, or as in the file |
| T | how many records, and of a number the total, average, lowest and highest |
| M | more: copy these records to a new table, add those of another one, print, pack, empty the table, change its fields |

- **The fields** of a table can get another name, kind, length or place without losing what is in them. The records go to a new table first, and the old one is only erased when that is complete: so the
  disk needs room for both.
- Changes are written to the disk when you leave the list, or earlier when there are many.
- From your own program: `RUN dbu WITH "menu;customer"` opens that table at once, and at the end starts `menu`.
- On a 1541 an index on 1,500 records takes some ten minutes. A faster drive needs much less.

---

**The shop: a complete business program.** `samples/shop` keeps the customers, articles and stock of a small business, makes quotes and invoices, notes payments and prints
lists. `./build.sh run shop` starts it, and `./build.sh run shop print` gives it a printer. At the first start you choose between an example and an empty shop. What you enter stays on `build/shop.d64`, also when you build again.

| Program | |
|---|---|
| `shop.prg` | the menu, the settings, the date, the example |
| `people.prg` | customers |
| `goods.prg` | articles and stock |
| `invoice.prg` | quotes and invoices, up to 15 lines each |
| `money.prg` | payments, who owes money, what to order, the totals for each month with the tax |
| `pcfiles.prg` | files for a spreadsheet, and back: see [SHOP.md](SHOP.md) |

It shows how to make something bigger than the memory: six programs that start each other with `RUN` and pass on the name of the business, one file with what they share (`common.prg`), and smaller files that are
loaded when they are needed. On a stock 1541 that takes patience: saving an invoice or a payment takes one to two minutes.

## 15 When something goes wrong

**The compiler** stops at the first mistake and tells the line. "Not there yet" means that Clipper has it, but Ketch doesn't.

**On the C64** the program ends with a message such as `Error in line 12: wrong type`, or `Error in INVOICE, line 3: ...`. Changes in tables are saved first.

**Catching an error.** A program that people rely on shouldn't just stop because the disk is full. Between `BEGIN SEQUENCE` and `END` an error doesn't end the program: it goes on behind `RECOVER`, and
`MESSAGE()` tells what was wrong.

```ketch
BEGIN SEQUENCE
   USE customer
   REPLACE city WITH "Zwolle"
   COMMIT
   ? "Saved"
RECOVER
   ? "Not saved: " + MESSAGE()
END
```
```output
Saved
```

What was changed stays in memory, so the program can ask to make room on the disk and try `COMMIT` again: see `BEGIN SEQUENCE` in the [reference](REFERENCE.md). `BREAK` goes to `RECOVER` on purpose,
out of any number of procedures.

| Message | Often the cause is |
|---|---|
| wrong type | a text where a number is needed, or the other way round: use `STR()` or `VAL()` |
| no such variable | a typing error, or a field while its table isn't the selected one |
| number too big | a result over the limit, or a number that doesn't fit in its field |
| division by zero | |
| text longer than 255 | |
| out of memory | too many tables or too much code at the same time: see chapter 14 |
| too many variables | more than 207 at a time, the elements of arrays included |
| no such element | the number of an array element is 0, or higher than the array is long |
| too many calls | more than 32 at once, or too many `LOCAL`s in them: often a procedure that calls itself for ever |
| no table is open | `USE` is missing, or another work area is selected |
| no such field | `INDEX ON` or `REPLACE` with a name that isn't in this table |
| not a key for an index | use `UPPER(textfield)`, a number field, or a date field |
| no index is open | `SEEK` without `INDEX ON` or `SET INDEX TO` |
| bad file name | more than 16 characters with its ending, or empty |
| not on the screen | a line over 24 or a column over 79 |
| too many GETs, PROMPTs or keys | more than 24 `GET`s, 16 `PROMPT`s or 24 keys of `SET KEY` |
| CONTINUE without LOCATE | |
| no table with this alias is open | |
| no printer | it is off, or not device 4: test with `ISPRINTER()` |
| Error in place 1234 | the file with the line numbers (`.KL`) isn't on the disk. `ketch.py -l` lists the places |
| A file of the program ... | KETCH.OPEN, KETCH.INDEX, KETCH.SAVE, KETCH.BIG, KETCH.MERGE, KETCH.PRINT, KETCH.FILES, KETCH.COPY, KETCH.GAME, KETCH.EXTRA, KETCH.TEXT or a .KP file isn't on the disk, or comes from another build |
| 62,FILE NOT FOUND and the like | what the drive said |

---

## 16 All statements

The details are in `REFERENCE.md`.

`[ ]`: can be left out. `|`: one of these. *scope*: see chapter 9.

| Statement | |
|---|---|
| `? value, value ...` | print on a new line |
| `?? value, value ...` | print on the same line |
| `name = value`, `name := value`, `name[n] = value` | give a variable a value |
| `@ line, col SAY value [PICTURE p]` | print at a place |
| `@ line, col [SAY text] GET name [PICTURE p] [RANGE low, high] [VALID condition]` | a field of a form; at most 24 |
| `@ line, col TO line, col [DOUBLE]` | a box |
| `@ line, col CLEAR [TO line, col]` | make part of the screen empty |
| `@ line, col` | the rest of the line empty |
| `@ t, l, b, r BOX signs` | a box with your own signs |
| `@ line, col PROMPT text [MESSAGE text]` | a line of a menu |
| `ACCEPT [text] TO name` | let the user type a line |
| `APPEND BLANK` | add an empty record |
| `APPEND FROM table [scope]` | add the records of another table |
| `APPEND FROM file [scope] SDF` or `DELIMITED` | ... or the lines of a text file |
| `AVERAGE values TO names [scope]` | the average of all records |
| `CLEAR` | make the screen empty |
| `BEGIN SEQUENCE` · `RECOVER` · `END` | catch errors |
| `BREAK` | go to `RECOVER` or `END` |
| `CLEAR GETS` | forget the fields of the form; in a procedure of `SET KEY`: end the form |
| `CLEAR TYPEAHEAD` | forget keys that were pressed already |
| `CLOSE DATABASES` | save and close all tables |
| `CLOSE INDEX` | close the index of this table |
| `COMMIT` | save all changes now |
| `CONTINUE` | the next record for `LOCATE` |
| `COPY FILE file TO file` | copy a file |
| `COPY STRUCTURE [EXTENDED] TO name` | an empty table with the same fields; or a table that tells what the fields are |
| `COPY TO name [FIELDS names] [scope]` | copy records to a new table |
| `COPY TO file ... SDF` or `DELIMITED` | ... or to a text file, for a PC program |
| `COUNT TO name [scope]` | count records |
| `CREATE TABLE name (field type(length, decimals), ...)` | make a table and open it |
| `CREATE name [FROM table]` | make a table from a list of its fields; or an empty list |
| `DECLARE name[n], ...` | make arrays |
| `DELETE [scope]` | mark as deleted |
| `DO name [WITH value, value ...]` | call a procedure |
| `DO CASE` · `CASE condition` · `OTHERWISE` · `ENDCASE` | choose one of many |
| `DO WHILE condition` · `ENDDO` | repeat as long as it is true |
| `EJECT` | go to the next page on the printer |
| `ERASE file`, `DELETE FILE file` | delete a file |
| `EXIT` | leave the loop |
| `FOR name = first TO last [STEP n]` · `NEXT` | repeat and count |
| `FUNCTION name[(names)]` | begin a function |
| `GO n`, `GO TOP`, `GO BOTTOM` | to a record, the first, the last |
| `IF condition` · `ELSEIF condition` · `ELSE` · `ENDIF` | choose |
| `INDEX ON UPPER(field) TO name` | make an index; without `UPPER()` for a number or a date |
| `KEYBOARD text` | press these keys |
| `LOCAL name [:= value], ...` | variables of this procedure only |
| `LOCATE [scope] FOR condition` | find a record without an index |
| `LOOP` | the next round of the loop |
| `MENU TO name` | let the user choose one of the `PROMPT`s |
| `PACK` | take deleted records out of the file |
| `PARAMETERS name, name ...` | names for what the caller gives; or put them in `( )` |
| `PRIVATE name [:= value], ...` | variables of this procedure and those it calls |
| `PROCEDURE name[(names)]` | begin a procedure |
| `PUBLIC name [:= value], ...` | variables for the whole program |
| `QUIT` | end the program |
| `READ` | let the user fill in the `GET`s |
| `RECALL [scope]` | take the mark of `DELETE` off |
| `REINDEX` | make the open index again |
| `RENAME file TO file` | give a file another name |
| `REPLACE [scope] field WITH value, ...` | change fields |
| `RESTORE SCREEN [FROM name]` | put back what `SAVE SCREEN` kept |
| `RETURN [value]` | back to the caller |
| `RUN program [WITH text]` | end this program and start another one |
| `SAVE SCREEN [TO name]` | keep the whole screen; better only a window, with `SAVESCREEN()` |
| `SEEK value` | find in the index |
| `SELECT n`, `SELECT alias` | work with another table |
| `SET COLOR TO [text/background, ...]` | the colours |
| `SET CONSOLE ON`, `OFF` | show what `?` prints on the screen or not |
| `SET CURSOR ON`, `OFF` | show the cursor in a form or not |
| `SET DATE BRITISH`, `FRENCH`, `AMERICAN` or `ANSI` | how dates look |
| `SET DELETED ON`, `OFF` | hide deleted records or not |
| `SET DEVICE TO SCREEN`, `PRINT` | where `@ ... SAY` goes |
| `SET EXACT ON`, `OFF` | how `=` compares texts |
| `SET FILTER TO [condition]` | only see some of the records |
| `SET INDEX TO [name]` | open an index |
| `SET KEY n TO [procedure]` | call a procedure when this key is pressed |
| `SET MESSAGE TO [line [CENTER]]` | where the messages of a menu come |
| `SET ORDER TO 0`, `1` | the order of the file, or that of the index |
| `SET PRINT ON`, `OFF` | print what `?` shows or not |
| `SET PRINTER TO [name]` | print to a file; without a name to the printer |
| `SET PROCEDURE TO name` | add the procedures of another file |
| `EXTERNAL name` | a function that is only used in the text of a macro: put its file on the disk |
| `SET RELATION TO [value INTO alias, ...]` | another table follows this one |
| `SET SOFTSEEK ON`, `OFF` | what `SEEK` does when it finds nothing |
| `SKIP [n]` | n records further (1); `SKIP -1` goes back |
| `STATIC name [:= value], ...` | private variables that keep their value |
| `STORE value TO name, name ...` | give more variables the same value |
| `SUM values TO names [scope]` | add up over all records |
| `TEXT` · `ENDTEXT` | show the lines between them as they are |
| `USE name [INDEX name] [ALIAS name]` | open a table; `USE` alone closes it |
| `WAIT [text] [TO name]` | print a text and wait for a key |
| `ZAP` | take all records out of the table |

File names stand without quotes, or as an expression between brackets: `USE (name)`.

---

## 17 All functions

The details are in `REFERENCE.md`.

| Function | gives | Example |
|---|---|---|
| `ABS(n)` | the number without its minus | `ABS(-3)` is 3 |
| `ACOPY(from, to [, first [, n [, place]]])` | copies elements | |
| `ACHOICE(t, l, b, r, a [, ...])` | a list to choose from: the number of the element, or 0 | |
| `ADIR(pattern [, a])` | how many files there are with such a name, like `*.DBF` or `INV??.DBF`; the names go to the array | |
| `ADEL(a, n)`, `AINS(a, n)` | takes element n out, or makes room there | |
| `AFIELDS(names [, types [, lengths [, decimals]]])` | what is in the table, in arrays; gives the number of fields | |
| `AFILL(a, value [, first [, n]])` | gives elements this value | |
| `ALIAS([area])` | the alias of a table | |
| `ALLTRIM(text)` | without blanks in front and at the end | |
| `ASC(text)` | the code of the first character | `ASC("A")` is 65 |
| `ASCAN(a, value [, first [, n]])` | the number of the element with this value, or 0 | |
| `ASORT(a [, first [, n]])` | puts elements in order | |
| `AT(what, text)` | where it begins, or 0 | `AT("l", "Hello")` is 3 |
| `BOF()` | tried to go before the first record? | |
| `CDOW(date)`, `CMONTH(date)` | the name of the day, of the month | |
| `CHR(n)` | the character with this code | `CHR(65)` is "A" |
| `COL()` | the column of the cursor | |
| `CTOD(text)` | a date | `CTOD("25/12/2026")` |
| `DATE([date])` | today; with a date: this is today | |
| `DAY(date)` | 1 to 31 | |
| `DBEDIT([t, l, b, r [, ...]])` | the table as a list on the screen | |
| `DELETED()` | is the record marked as deleted? | |
| `DOW(date)` | day of the week, 1 is Sunday | |
| `DTOC(date)` | the date as text | `"25/12/2026"` |
| `DTOS(date)` | the date as YYYYMMDD | `"20261225"` |
| `EMPTY(value)` | only blanks, 0, .F. or no date? | `EMPTY("  ")` is .T. |
| `EOF()` | past the last record? | |
| `ERROR()` | the number of the error that was caught | |
| `FCOUNT()` | the number of fields | |
| `FIELD(n)` | the name of field n | |
| `FIELDDECI(n)`, `FIELDSIZE(n)` | its decimals, and how long it is | |
| `FILE(name)` | is this file on the disk? Without an ending it means .DBF | `FILE("names.64x")` |
| `FOUND()` | did the last SEEK, LOCATE or CONTINUE find something? | |
| `GLIDE(letters, columns, lines, step, bottom)` | for games: small tiles with letters go down smoothly; see "Graphics and sound" in the reference | |
| `HIT(a, b)` | do two sprites touch? | |
| `IIF(condition, a, b)` | a if it is true, else b | `IIF(n = 1, "day", "days")` |
| `INDEXEXT()` | the ending of an index file | `INDEXEXT()` is ".64X" |
| `INDEXKEY(n)` | the key of the index: 0 the one that gives the order | |
| `INKEY([seconds])` | the number of the key pressed, or 0 | |
| `INT(n)` | without decimals | `INT(-2.7)` is -2 |
| `ISCOLOR()` | always .T. | `ISCOLOR()` is .T. |
| `ISPRINTER()` | is there a printer? | |
| `JOY(port, what)` | the joystick or the keys: `"X"` and `"Y"` give -1, 0 or 1, `"F"` is the button | |
| `LASTKEY()` | the last key; 27 is RUN/STOP, 13 RETURN | |
| `LASTREC()`, `RECCOUNT()` | the number of records | |
| `LEFT(text, n)` | the first n characters | `LEFT("Ketch", 3)` is "Ket" |
| `LEN(text)`, `LEN(array)` | the number of characters, or of elements | `LEN("Ketch")` is 5 |
| `LINE(x1, y1, x2, y2 [, how])` | a line between two points of the screen, 320 by 200 | |
| `LOWER(text)` | in small letters | |
| `LTRIM(text)` | without blanks in front | `LTRIM(STR(5))` is "5" |
| `MAX(a, b)`, `MIN(a, b)` | the bigger, the smaller; dates too | `MAX(3, 7)` is 7 |
| `MOD(a, b)` | the remainder, with the sign of b (`a % b`: that of a) | `MOD(17, 5)` is 2 |
| `MESSAGE()` | what was wrong: the error that was caught | |
| `MONTH(date)` | 1 to 12 | |
| `MOVESPRITE(x, y, dx, dy [, first])` | for games: moves many sprites in one call; the first four are arrays | |
| `NEXTKEY()` | the key that `INKEY()` will give | |
| `PCOUNT()` | how many values the caller gave | |
| `PEEK(address)`, `POKE(address, value)` | read or write the memory of the C64 | |
| `PLOT(x, y [, how])` | a point | |
| `PROW()`, `PCOL()` | line and column on the printed page | |
| `RANDOM(n)` | a random number from 1 to n | |
| `RAT(part, text)` | the last place of a text in another, or 0 | `RAT("an", "banana")` is 4 |
| `READVAR()` | the name of the field that is being filled in | |
| `RECNO()` | the number of the record | |
| `REPLICATE(text, n)` | the text n times | `REPLICATE("-", 5)` is "-----" |
| `RESTSCREEN(top, left, bottom, right, window)` | puts back what `SAVESCREEN()` kept | |
| `RIGHT(text, n)` | the last n characters | `RIGHT("Ketch", 3)` is "tch" |
| `ROUND(n, decimals)` | rounded; -2: to hundreds | `ROUND(2.345, 2)` is 2.35 |
| `ROW()` | the line of the cursor | |
| `SAVESCREEN(top, left, bottom, right)` | keeps a part of the screen, for a window over it | |
| `SCROLL(top, left, bottom, right, n)` | moves a part of the screen n lines up; 0: makes it empty | |
| `SECONDS()` | seconds, to measure how long something takes | |
| `SELECT()` | the number of the work area | |
| `SETPRC(line, col)` | makes these the new `PROW()` and `PCOL()`, without printing | |
| `SHAPE(picture [, line, text])` | the picture of a sprite | |
| `SOUND(frequency, ticks [, wave [, voice]])` | a sound, while the program goes on | |
| `SPACE(n)` | n blanks | |
| `SPRITE(n [, x, y [, colour [, picture [, size]]]])` | shows or moves a sprite | |
| `SQRT(n)` | square root | |
| `STR(n [, width [, decimals]])` | the number as text; with only a width: without decimals | `STR(7.5, 6, 2)` is "  7.50" |
| `STRTRAN(text, old [, new])` | puts new in the place of every old | |
| `STUFF(text, from, n, new)` | takes n characters out and puts another text there | |
| `SUBSTR(text, from [, n])` | a part | `SUBSTR("Ketch", 2, 3)` is "etc" |
| `TONE(frequency, ticks)` | a sound; 18 ticks are a second | |
| `TRANSFORM(value, picture)` | as text in this form | `TRANSFORM(1234.5, "9,999.99")` is "1,234.50" |
| `TRIM(text)`, `RTRIM(text)` | without blanks at the end | |
| `TYPE(name)` | the kind of this field or variable, or of the condition in a text; `UE`: it is wrong | |
| `UPDATED()` | has something been typed in the last `READ`? | |
| `UPPER(text)` | in capitals | |
| `VAL(text)` | the number in a text | `VAL("12.50")` is 12.50 |
| `VALTYPE(value)` | what kind of value: `C`, `N`, `D`, `L`, `A`, `U` | |
| `WAITSCREEN()` | for games: wait until the picture is drawn, so that things move smoothly | |
| `YEAR(date)` | | |

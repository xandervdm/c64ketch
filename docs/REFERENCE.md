# C64 Ketch: reference

The whole language: first how it works, then every statement and every function in alphabetical order. You need no other book. New to programming? Begin with `TUTORIAL.md`; `MANUAL.md` explains more, step by step.

**How to read it.** Words in capitals are typed as they are (small letters work too). `[ ]` can be left out, `|` means one of
these, `...` more of the same. *condition* is anything that is `.T.` or `.F.`. The examples have been compiled and run by the tests; they use the
tables `customer.dbf` (40 customers) and `orders.dbf` from `samples`.

**Contents:** [The language](#the-language) · [Finding what you need](#finding-what-you-need) · [Statements](#statements) · [Scope: which records](#scope) · [Functions](#functions) · [Operators](#operators) ·
[Picture](#picture) · [Graphics and sound](#graphics-and-sound) · [Keys](#keys) · [Limits](#limits) · [Messages](#messages) · [How long things take](#how-long-things-take) · [The compiler](#the-compiler) · [If you know Clipper](#if-you-know-clipper)

---

# The language

You need nothing else to work with Ketch: this part tells the rules, and the rest of this file has every statement and function. Ketch follows **Clipper**, a language for the PC of 1987 that itself
followed dBASE. You don't have to know those; where Ketch differs from Clipper it says so, for who does.

## A program

A program is a text file `name.prg`, written on a PC or Mac. One statement on each line. Capitals or small letters make no difference, except inside a text. Blanks in front of a line are free: use them to
show what belongs together. Of the words of a statement four letters are enough: `PROC` is `PROCEDURE`.

```ketch
* A line that begins with a star is a comment
LOCAL price := 12.50, n                 && so is what comes behind these signs
n = 3
IF price * n > 30
   ? "That is", price * n
ENDIF
? "A long statement can go on in " + ;
  "the next line"
```
```output
That is         37.50
A long statement can go on in the next line
```

The program begins at the first line and ends at `RETURN`, `QUIT` or the first `PROCEDURE` or `FUNCTION`. What comes behind that only runs when it is called. A program can also begin with `PROCEDURE Main`.

## Values

| Kind | Letter | In a program | |
|---|---|---|---|
| Text | `C` | `"Smith"`, `'say "hi"'`, `[it's]` | 0 to 255 characters. Choose signs around it that are not in it |
| Number | `N` | `5`, `-12.50` | exact decimals: 0.1 + 0.2 is 0.3 |
| Date | `D` | `CTOD("26/12/2026")` | can be empty: `CTOD("")` |
| Yes or no | `L` | `.T.`, `.F.` | also what a condition gives |
| Array | `A` | `DECLARE a[10]` | a row of variables |
| Nothing | `U` | | a variable or array element that has no value yet |

A variable has no fixed kind: it gets the kind of the value that it is given. A field of a table does have one. Kinds are never changed by themselves: `"5" + 1` stops with "wrong type". These do it:

| From | To a text | To a number | To a date |
|---|---|---|---|
| number | `STR(n, 8, 2)`, `LTRIM(STR(n))`, `TRANSFORM(n, "9,999.99")` | | |
| text | | `VAL(s)` | `CTOD(s)` |
| date | `DTOC(d)`, `DTOS(d)` | `DAY(d)`, `MONTH(d)`, `YEAR(d)` | |
| yes or no | `IIF(l, "yes", "no")` | `IIF(l, 1, 0)` | |

**Numbers** have at most 6 decimals. Without decimals they go up to 2,147,483,647, with two up to 21,474,836.47. A result keeps the decimals it needs: 1.25 * 0.5 is 0.625. If there is no room for all of them the last ones
are rounded; if it is still too big the program stops with "number too big". Dividing gives up to 6 decimals and shows 2, or more if one of the numbers has more. So `1 / 3 * 3` is 0.999999: use `ROUND()` for money
before you compare.

```ketch
? 0.1 + 0.2 = 0.3, 7 / 2, 1 / 3
? 19.99 * 0.15, ROUND(19.99 * 0.15, 2)
```
```output
.T.          3.50          0.33
         2.9985          3.00
```

**Dates.** Add days, or take one date from another: the answer is a number of days. An empty date stays empty when you add days to it. How they are typed and shown is chosen with [SET DATE](#set-date).

```ketch
due = CTOD("26/12/2026") + 30
? due, due - CTOD("01/01/2027"), CDOW(due)
```
```output
25/01/2027         24 Monday
```

## Variables

A name has letters, digits and `_`, begins with a letter or `_`, and counts to 10 characters. `name = value` makes a variable if it isn't there. Who can see it?

| | Seen by | Until |
|---|---|---|
| `LOCAL x` | only this procedure | it ends |
| `STATIC x` | only this procedure | the program ends: it keeps its value between calls |
| `PRIVATE x`, or not declared | this procedure, and all that it calls | it ends |
| `PUBLIC x` | the whole program | the program ends |

Use `LOCAL` where you can: nobody else can change it by accident, and it is a bit quicker. Declare at the top of the procedure. The value behind `:=` is the first one; without it the variable has no value (`PUBLIC`: `.F.`).

```ketch
x = 1
y = 1
DO Inner
? x, y

PROCEDURE Inner
LOCAL x := 100                          && another x than that of the caller
x = x + 1
y = y + 1                               && not declared here: this is the one of the caller
RETURN
```
```output
         1          2
```

**A field with the same name.** While a table is open, its fields come before variables with that name: `? city` shows the field. A `LOCAL` or `STATIC` comes before the field. `name = value` always means the variable; a field is
changed with `REPLACE`. `M->city` is always the variable, `customer->city` always the field.

## Arrays

`DECLARE a[10]` (or `LOCAL a[10]`, `PUBLIC a[10]`) makes the elements `a[1]` to `a[10]`. The number can be calculated: `a[i + 1]`. An array has one row: for lines and columns together use `a[(line - 1) * 8 + column]`.
The elements can be of different kinds, and have no value at first.

An array that is handed to a procedure is the array itself, not a copy; so is `b = a`. `LEN(a)` tells how many elements it has. Every element counts as one of the 207 variables that there can be.
See `ACOPY`, `ADEL`, `ADIR`, `AFIELDS`, `AFILL`, `AINS`, `ASCAN` and `ASORT`.

## Procedures and functions

A **procedure** does something: `DO Heading WITH "Customers"`. A **function** gives a value: `total = Vat(price)`. Both can be called from everywhere, also by themselves.

```ketch
DO Heading WITH "Prices"
? Vat(100), Vat(100, 6)

PROCEDURE Heading(text)
? text
? REPLICATE("-", LEN(text))
RETURN

FUNCTION Vat(amount, rate)
IF PCOUNT() < 2                         && only one value was given
   rate = 15
ENDIF
RETURN ROUND(amount * rate / 100, 2)
```
```output
Prices
------
        15.00          6.00
```

- **What the caller gives.** `DO name WITH a` hands over the variable itself: if the procedure changes it, `a` changes. `DO name WITH (a)` gives a copy. A function gets a copy: `f(a)`; `f(@a)` hands over the variable.
- **Fewer values** than there are names: the others have no value. `PCOUNT()` tells how many came.
- **A function as a statement**: `Beep()` alone on a line; its value is forgotten.
- **In other files.** `DO invoice` without a procedure of that name in the program: the compiler looks for `invoice.prg` beside it. That part is loaded from the disk when it is called, so a program can be much bigger than
  the memory. `SET PROCEDURE TO tools` adds the procedures of `tools.prg` to the part that stays in memory.
- **Calling itself** is possible, 32 levels deep at most, and fewer with many variables.

## Macros

`&name` uses the text in a variable as the name of a field or variable. So the user can choose a column:

```ketch
USE customer
f = "city"
? f, "is", &f
SET FILTER TO UPPER(&f) = "LYON"
GO TOP
? TRIM(lastname), &f
```
```output
city is Auckland
Dubois Lyon
```

It can stand in values, in `GET`, `REPLACE &f WITH`, `INDEX ON &f`, `SET FILTER`, `SELECT &name`, `USE &file`, `RUN &name`, `SET COLOR TO &c` and before `=`.

**A whole calculation or condition.** In a value there can be more than a name in the text: `COUNT FOR &f`, `IF &f`, `SET FILTER TO &f`, `x = &f`. `&(value)` does the same with any value. So the user can type a condition; `TYPE()` tells
first if it is right.

```ketch
USE customer
f = "balance > 100 .AND. country = 'Canada'"
IF TYPE(f) = "L"
   COUNT FOR &f TO n
   ? n
ENDIF
GO TOP
w = "balance / 2"
? &w, &(w + " + 1")
```
```output
         1
       625.25        626.25
```

The program is translated on the PC, but such a text on the C64, the first time that it is used. What to know about that:

- It takes a second or so, and on a stock 1541 more than ten the first time, because the translator is loaded: three files, NAME-EV.KP, NAME-SC.KP and NAME-TR.KP, that the compiler puts on the disk. After that the same text takes 0.02 seconds.
- What was made of the last texts is kept, at most six, as long as they fit in 160 bytes. That is also the most for one: some 140 characters. In a loop over a table use no more than two or three different ones.
- It can use fields, `alias->field`, `PRIVATE` and `PUBLIC` variables, elements of arrays, all operators, the functions of Ketch that give a value, and your own functions that are in the program. A function in a file of its own that
  is only used in such texts must be named with [EXTERNAL](#external). `LOCAL` variables have no name, and can't be used. Not possible in them: `:=`, `@`, a macro, `RIGHT()` and `MOD()` with `IIF()`, `.AND.` or `.OR.` as their last value.
- `SET FILTER TO &f` keeps the text: `f` can change afterwards, or be a `LOCAL`. An empty text: no filter. A filter that is written with a macro in it, `SET FILTER TO UPPER(&f) = "A"`, uses what is in `f` at every record.
- If the text is wrong, the program stops with "no such variable" (or "wrong type"), at the line where the macro stands.
- It needs memory: 5 KB of code comes and goes while a text is translated. "Out of memory"? Put big procedures in files of their own.
- In other places, `GET`, `REPLACE &f`, `SELECT`, before `=`, and `alias->&f`, a macro is one name.

**A name of parts.** What is glued behind a point belongs to the name: with `f = "price"`, `&f.2` is `price2`. A point alone only ends it. If the name is that of an array, `&f[3]` is its third element.

**In a text**, `&name` or `&name.` is replaced by the text in that variable. If there is no such variable, or something else than a text is in it, it stays as it is, so `"R&D"` is safe. The same goes for a file name without
quotes: `USE cust&year`.

```ketch
DECLARE price2[2]
f = "price"
&f.2[1] = 12.5
file = "customer"
? "The file is &file..dbf", price2[1]
```
```output
The file is customer.dbf         12.5
```

## Tables

A **table** is a file NAME.DBF on the disk: every **record** (a customer) has the same **fields** (name, city). It is the format of dBASE III, so spreadsheets and databases on a PC can open it. The kinds of fields are in
[CREATE](#create).

`USE customer` opens it. One record is always the **current** one: `? city` is its city. These go to another: `GO`, `SKIP`, `LOCATE`, `SEEK`. The classic loop over a table:

```ketch
USE customer
total = 0
DO WHILE .NOT. EOF()
   IF country = "Ireland"
      ? TRIM(lastname) + ", " + city
      total = total + balance
   ENDIF
   SKIP
ENDDO
? "Together", total
```
```output
O'Brien, Dublin
Murphy, Cork
Together       1060.40
```

- **The end.** After the last record `EOF()` is `.T.`: there is no current record then, and the fields are empty. `SKIP -1` at the first one makes `BOF()` `.T.`
- **Adding:** `APPEND BLANK` and `REPLACE`. **Changing:** `REPLACE field WITH value`. **Taking out:** `DELETE` marks a record, `PACK` takes the marked ones away for good.
- **A text field always has its full width**, with blanks behind it: use `TRIM()`.
- **Saving.** Changes stay in memory until `COMMIT`, `CLOSE`, another `USE` or the end of the program. Use `COMMIT` after everything that must not get lost.
- **Marked records** are still seen, until `SET DELETED ON`.
- **More tables** can be open at the same time, 6 at most, each in its own **work area**: `SELECT 2` and then `USE orders`. `orders->amount` is a field of a table in another area. Each area has its own current record,
  index and filter. [SET RELATION](#set-relation) makes one table follow another.

## Indexes

An index is a file NAME.64X with the order of one field. With it a table is seen in that order, and `SEEK` finds a value at once, without looking at every record.

```ketch
USE customer
INDEX ON UPPER(lastname) TO custname    && makes it; the next time: SET INDEX TO custname
GO TOP
? "First:", lastname
SEEK "MUR"
IF FOUND()
   ? "Found:", lastname
ENDIF
```
```output
First: Adams
Found: Murphy
```

- The field is a text, with `UPPER()` around it, a number or a date. Of a text the first 10 characters decide the order.
- Keep the index open while the table changes: then it follows. If it was closed, `SET INDEX TO` sees that and makes it again.
- One index at a time for each open table. For another order: `INDEX ON` another field, or `SET INDEX TO` another index.
- A loop over a whole big table is fastest in the order of the file: `SET ORDER TO 0`.

## The disk

A name has at most 16 characters with its ending. Capitals make no difference. Without an ending Ketch uses `.DBF` for a table and `.64X` for an index; `ERASE`, `RENAME` and `COPY FILE` need the whole name. Ketch works with the drive that the program came from.

| File | |
|---|---|
| `NAME` | the program: `LOAD "NAME",8` and `RUN` |
| `NAME.KR` | the same program for `RUN` from another Ketch program |
| `*.KP` | procedures from other files, loaded when they are called. They belong to one program |
| `NAME.KL` | the line numbers, for messages. Without it the message has a "place" instead of a line |
| `KETCH.*` | parts of Ketch itself, loaded when they are needed: all 8 must be on the disk, `KETCH.GAME` for a program with [graphics](#graphics-and-sound), and `KETCH.EXTRA` for one with `SAVE SCREEN`, `SAVESCREEN()`, `SCROLL()`, `ALIAS()`, `INDEXKEY()` or `NEXTKEY()`, and `KETCH.TEXT` for one with `SDF` or `DELIMITED`. The compiler sees which |
| `*.DBF`, `*.64X` | tables and indexes |
| `*.PRN` | what was printed to a file |

All files of a program belong together: after compiling, use the new ones of all of them. `ketch.py name.prg -d` makes a disk with everything.

---

# Finding what you need

| I want to ... | |
|---|---|
| show something | [?](#-and-), [@ ... SAY](#--say), [@ ... TO](#--to) (boxes), [CLEAR](#clear), [SET COLOR](#set-color), [TEXT](#text), [SAVESCREEN()](#savescreentop-left-bottom-right), [SCROLL()](#scrolltop-left-bottom-right-lines), [TRANSFORM()](#transformvalue-picture), [Picture](#picture) |
| let the user type | [@ ... GET](#--get) and [READ](#read), [ACCEPT](#accept), [WAIT](#wait), [INKEY()](#inkeyseconds), [CLEAR GETS](#clear-gets), [Keys](#keys), [LASTKEY()](#lastkey), [UPDATED()](#updated) |
| let the user choose | [@ ... PROMPT](#--prompt) and [MENU TO](#menu-to), [ACHOICE()](#achoicetop-left-bottom-right-array--can--function--first--line), [DBEDIT()](#dbedittop-left-bottom-right--columns--function--pictures--headings), [SET KEY](#set-key), [KEYBOARD](#keyboard) |
| choose and repeat | [IF](#if), [DO CASE](#do-case), [IIF()](#iifcondition-a-b), [DO WHILE](#do-while), [FOR](#for), [LOOP](#loop), [EXIT](#exit) |
| make parts of a program | [PROCEDURE](#procedure), [FUNCTION](#function), [DO](#do), [RETURN](#return), [RUN](#run), [SET PROCEDURE](#set-procedure), [LOCAL](#local), [PRIVATE](#private), [PUBLIC](#public), [STATIC](#static) |
| catch errors | [BEGIN SEQUENCE](#begin-sequence), [BREAK](#break), [MESSAGE()](#message), [ERROR()](#error) |
| open and make tables | [USE](#use), [CREATE](#create), [COPY STRUCTURE](#copy-structure), [SELECT](#select), [CLOSE](#close), [COMMIT](#commit) |
| go to a record | [GO](#go), [SKIP](#skip), [LOCATE](#locate), [CONTINUE](#continue), [SEEK](#seek), [EOF()](#eof), [BOF()](#bof), [FOUND()](#found), [RECNO()](#recno), [LASTREC()](#lastrec) |
| change records | [APPEND BLANK](#append-blank), [REPLACE](#replace), [DELETE](#delete), [RECALL](#recall), [PACK](#pack), [ZAP](#zap) |
| see only some records, or in order | [SET FILTER](#set-filter), [INDEX ON](#index-on), [SET INDEX](#set-index), [SET ORDER](#set-order), [SET DELETED](#set-deleted), [SET RELATION](#set-relation) |
| calculate over a table | [SUM](#sum), [COUNT](#count), [AVERAGE](#average), [Scope](#scope) |
| copy | [COPY TO](#copy-to), [APPEND FROM](#append-from), [COPY FILE](#copy-file), [ERASE](#erase), [RENAME](#rename), [FILE()](#filename), [ADIR()](#adirpattern--array) |
| print | [SET PRINT](#set-print), [SET DEVICE](#set-device), [SET PRINTER](#set-printer), [EJECT](#eject), [ISPRINTER()](#isprinter), [PROW()](#prow), [PCOL()](#pcol) |
| work with texts | [SUBSTR()](#substrtext-from--n), [LEFT()](#lefttext-n), [RIGHT()](#righttext-n), [TRIM()](#trimtext), [ALLTRIM()](#alltrimtext), [UPPER()](#uppertext), [AT()](#atwhat-text), [STRTRAN()](#strtrantext-old--new), [LEN()](#lentext-or-array), [REPLICATE()](#replicatetext-n) |
| work with numbers | [ROUND()](#roundnumber-decimals), [INT()](#intnumber), [ABS()](#absnumber), [MOD()](#moda-b), [MAX()](#maxa-b), [MIN()](#mina-b), [SQRT()](#sqrtnumber), [STR()](#strnumber--width--decimals), [VAL()](#valtext) |
| work with dates | [DATE()](#datedate), [CTOD()](#ctodtext), [DTOC()](#dtocdate), [DAY()](#daydate), [MONTH()](#monthdate), [YEAR()](#yeardate), [DOW()](#dowdate), [CMONTH()](#cmonthdate) |
| draw, or make a game | [Graphics and sound](#graphics-and-sound), [RANDOM()](#randomn), [TONE()](#tonefrequency-ticks), [MOVESPRITE()](#movespritex-y-dx-dy--first), [GLIDE()](#glideletters-columns-lines-step-bottom), [PEEK()](#peekaddress), [POKE()](#pokeaddress-value), [SECONDS()](#seconds) |

---

# Statements

### ? and ??

    ? [value, value ...]
    ?? value [, value ...]

Shows values. `?` begins a new line first, `??` goes on where the cursor is. Between the values comes a blank. Numbers are shown 10 wide, and the
decimals behind that; use `STR()` or `TRANSFORM()` for another form. `?` alone gives an empty line. At the bottom the screen scrolls.

After `SET PRINT ON` it is printed as well, after `SET CONSOLE OFF` it isn't shown.

```ketch
? "Total", 12.5, .T.
?? " and more"
? STR(12.5, 6, 2)
```
```output
Total         12.5 .T. and more
 12.50
```

### * and &&

    * text
    statement      && text

Comments. A `*` or the word `NOTE` at the beginning makes the whole line a comment; `&&` begins one behind a statement.

### ;

A `;` at the end of a line: the statement goes on in the next line.

### = and :=

    name = value
    name := value
    name[n] = value
    &name = value

Gives a variable or an array element a value. If the variable isn't there, it is made, and is private to this procedure. Both signs do the
same. This never changes a field, also if it has that name: use `REPLACE`.

### @ ... SAY

    @ line, column SAY value [PICTURE picture]

Shows a value at a place on the screen: line 0 to 24, column 0 to 79. After `SET DEVICE TO PRINT` it is a place on paper. See [Picture](#picture).

```ketch
@ 5, 10 SAY "Amount"
@ 5, 20 SAY 1234.5 PICTURE "9,999.99"
```

### @ ... GET

    @ line, column [SAY value] GET name [PICTURE picture] [RANGE low, high] [VALID condition]

Puts a field on the screen that the user can fill in at the next `READ`. *name* is a variable, an array element, a field of the selected table, or a macro
(`&f`). It must have a value already: that decides the kind and the width.

- `RANGE low, high`: for numbers and dates. One of them can be left out: `RANGE 1,` or `RANGE , today`.
- `VALID condition`: calculated when the user leaves the field. `.F.` keeps the cursor there. It can call a function of your own, which can show a message or
  search in a table, but can't have a form itself.

At most 24 fields at a time. RUN/STOP leaves the form; then `LASTKEY()` is 27.

```ketch
LOCAL name := SPACE(20), age := 0
@ 5, 5 SAY "Name" GET name VALID .NOT. EMPTY(name)
@ 6, 5 SAY "Age " GET age PICTURE "999" RANGE 0, 120
READ
```

### @ alone

    @ line, column

Makes the rest of that line empty, from the column on, and puts the cursor there.

### @ ... BOX

    @ top, left, bottom, right BOX signs

Draws a box with your own signs: eight characters, from the top left corner and clockwise. A ninth one fills the box; without it, what is inside stays. With fewer than eight the last one is used for the rest. A box down
to line 24 and column 79 has no bottom right corner: a character there would scroll the screen.

```ketch
@ 5, 10, 9, 30 BOX "╒═╕│╛═╘│"
@ 12, 10, 14, 30 BOX "********."
```

### @ ... TO

    @ line, column TO line, column [DOUBLE | INVERT]

Draws a box, from the top left corner to the bottom right one. `DOUBLE`: with double lines. `INVERT` draws nothing, but turns the characters of the first line round, blue on white; a second
time turns them back. (That is not in Clipper.)

```ketch
@ 5, 10 TO 9, 40 DOUBLE
@ 7, 12 SAY "In a box"
@ 7, 12 TO 7, 19 INVERT
```

### @ ... CLEAR

    @ line, column CLEAR [TO line, column]

Makes a part of the screen empty; without `TO` everything to the bottom right.

### @ ... PROMPT

    @ line, column PROMPT text [MESSAGE text]

A choice of a menu; see [MENU TO](#menu-to). At most 16. The message is shown while this choice is the chosen one, on the line of [SET MESSAGE](#set-message).

### ACCEPT

    ACCEPT [text] TO name

Begins a new line with the text, and lets the user type up to the end of the line. *name* gets what was typed, without the blanks behind it.

```ketch
ACCEPT "Your name: " TO name
? "Hello,", name
```

### APPEND BLANK

Adds an empty record at the end of the table, which is then the current one. Fill it with `REPLACE`, and save with `COMMIT`.

```ketch
USE customer
APPEND BLANK
REPLACE lastname WITH "Zeilstra", city WITH "Sneek"
? RECNO(), lastname, city
```
```output
        41 Zeilstra         Sneek
```

### APPEND FROM

    APPEND FROM table [scope]
    APPEND FROM file [scope] SDF | DELIMITED [WITH "character" | WITH BLANK]

Adds the records of another table, which must not be open. Fields with the same name are copied; a text that is too long is cut, and a number that doesn't fit becomes empty.
A condition behind `FOR` is about the fields of the other table. The whole table is written again, so there must be room for a second copy on the disk. Afterwards the first
record is the current one.

```ketch
USE customer
COPY STRUCTURE TO lyon
USE lyon
APPEND FROM customer FOR city = "Lyon"
? LASTREC(), lastname
```
```output
         1 Dubois
```

**From a text file.** The name gets `.TXT` behind it if it has no ending. Each line is a record, and its values go into the fields of the table in their order, so the names don't matter. `COPY TO` tells how such a file looks. The compiler can put one on
the disk: `python3 compiler/ketch.py my.prg -d prices.csv`.

- `SDF`: the columns must be as wide as the fields. `DELIMITED`: commas between the fields; quotes around a text are only needed if there is a comma in it. `WITH BLANK`: a blank between the fields, no quotes.
- Dates are 20261231 or 2026-12-31, logical values T, F, Y or N, and numbers have a point: 12.50. What is something else, or doesn't fit, becomes empty; a text that is too long is cut. Values that are missing at the end of the line are empty.
- `FOR` and `WHILE` are about the fields of the line, by the names in this table. `NEXT n`: the first n lines. `RECORD` isn't possible.
- `./build.sh files my prices.csv` puts a file on a disk that is there already, `build/my.d64`. It also changes letters with an accent, and semicolons into commas; with `-d` a file goes on the disk as it is, so then save it with code page 437.

```ketch
CREATE TABLE price (code C(4), name C(12), price N(7,2), day D)
APPEND BLANK
REPLACE code WITH "A1", name WITH "Rope, 10 m", price WITH 12.5, day WITH CTOD("31/12/2026")
COPY TO list DELIMITED
APPEND FROM list DELIMITED
GO 2
? RECCOUNT(), name, price, day
```
```output
         2 Rope, 10 m           12.50 31/12/2026
```

### AVERAGE

    AVERAGE value [, value ...] TO name [, name ...] [scope]

The average over all records, or those of the [scope](#scope). See [SUM](#sum).

```ketch
USE orders
AVERAGE amount TO a FOR paid
? a
```
```output
       460.06
```

### BEGIN SEQUENCE

    BEGIN SEQUENCE
       statements
    [RECOVER
       statements]
    END [SEQUENCE]

Catches errors. If something goes wrong between `BEGIN SEQUENCE` and `RECOVER`, also in a procedure that is called there, the program doesn't stop but goes on behind `RECOVER`, or behind `END`
if there is no `RECOVER`. `MESSAGE()` tells what was wrong. Without an error the part behind `RECOVER` is skipped.

`BREAK` does the same on purpose. `LOOP` and `EXIT` can't leave the first part; `RETURN` can. (`RECOVER` is from Clipper 5; in Summer '87 only `BREAK` comes there, not an error.)

```ketch
USE customer
BEGIN SEQUENCE
   USE nosuch
   ? "Never here"
RECOVER
   ? "It did not work:", MESSAGE()
END
```
```output
It did not work: 62,FILE NOT FOUND,00,00
```

**The disk is full?** What was changed is still in memory. Make room, and try `COMMIT` again:

```ketch
USE customer
REPLACE city WITH "Zwolle"
saved = .F.
DO WHILE .NOT. saved
   BEGIN SEQUENCE
      COMMIT
      saved = .T.
   RECOVER
      ? "Not saved: " + MESSAGE()
      WAIT "Make room on the disk, and press a key"
   END
ENDDO
? "Saved"
```
```output
Saved
```

If there is an index, open it again after such an error: `SET INDEX TO name`. (It is made again if it isn't right.)

### BREAK

Goes to the `RECOVER` or `END` of [BEGIN SEQUENCE](#begin-sequence), out of all procedures that were called since.

### CLEAR

Makes the screen empty. Fields that `GET` has put there are forgotten.

### CLEAR GETS

Forgets the fields that `GET` has put on the screen. In a procedure of [SET KEY](#set-key) it ends the `READ`: what was typed in the field is kept.

```ketch
SET KEY 5 TO Ready                      && cursor up: ready
name = SPACE(20)
@ 5, 5 SAY "Name" GET name
READ

PROCEDURE Ready
CLEAR GETS
RETURN
```

### CLEAR TYPEAHEAD

Forgets the keys that were pressed, by the user or by `KEYBOARD`, and not used yet.

### CLOSE

    CLOSE DATABASES
    CLOSE INDEX

`CLOSE DATABASES` saves and closes all tables with their indexes. `CLOSE INDEX` closes the index of the selected table; `USE` alone closes the
selected table.

### COMMIT

Writes all changes of all tables to the disk now. Without it, changes are written by `CLOSE`, `USE`, the end of the program (also after an error), and when about 2 KB of them are
waiting. Until then a power cut loses them: use it after each complete record.

### CONTINUE

Goes on with the search of the last [LOCATE](#locate).

Only behind a `LOCATE` in the same work area. `FOUND()` tells if there was another one.

### COPY FILE

    COPY FILE file TO file

Copies a file on the same disk. Both names must be complete: `COPY FILE customer.dbf TO backup.dbf`. The new one must not be there yet.

### COPY STRUCTURE

    COPY STRUCTURE TO table
    COPY STRUCTURE EXTENDED TO table

Makes an empty table with the fields of this one. With `EXTENDED`: a table with a record for each field, with the fields FIELD_NAME, FIELD_TYPE, FIELD_LEN and FIELD_DEC.
Such a table can be changed, and `CREATE ... FROM` makes a real one of it: that is how a program can make tables whose fields the user chooses.

```ketch
USE orders
COPY STRUCTURE EXTENDED TO fields
USE fields
DO WHILE .NOT. EOF()
   ? field_name, field_type, field_len, field_dec
   SKIP
ENDDO
```
```output
NUMBER     N          6          0
NAME       C         16          0
DAY        D          8          0
AMOUNT     N          9          2
PAID       L          1          0
```

### COPY TO

    COPY TO table [FIELDS name, name ...] [scope]
    COPY TO file [FIELDS name, name ...] [scope] SDF | DELIMITED [WITH "character"]

Copies the records to a new table, in the order of the index if there is one, with all fields or only some. Records marked as deleted keep their mark; with `SET DELETED ON`
they are left out. The records are read twice, once to count them.

```ketch
USE customer
COPY TO big FIELDS lastname, balance FOR balance > 9900
USE big
? LASTREC(), lastname, balance
```
```output
         1 Young                 12000.00
```

**A text file for the PC**, with a line for each record. The name gets `.TXT` behind it if it has no ending. Dates are written as 20261231, logical values as T and F.

- `SDF`: every field has its own columns, as wide as the field.
- `DELIMITED`: commas between the fields, blanks at the ends left out, and quotes around texts. LibreOffice, Excel and most programs can read that. `WITH "|"` puts another character around texts. That character inside a text is written twice.

```ketch
USE customer
COPY TO lyon.csv FIELDS lastname, city, balance, since FOR city = "Lyon" DELIMITED
```

makes the file LYON.CSV with this in it:

    "Dubois","Lyon",420.00,19861205

Close VICE, and `./build.sh files my` copies all `.CSV` and `.TXT` files of `build/my.d64` to `build/files/my`, and changes the letters into those of the PC. (`c1541 -attach build/my.d64 -read lyon.csv lyon.csv` copies it as it is: then choose code page 437 when you open it.)

### COUNT

    COUNT TO name [scope]

Counts records.

```ketch
USE customer
COUNT TO n FOR country = "Canada"
? n
```
```output
         2
```

### CREATE

    CREATE TABLE table (field type(length [, decimals]), ...)
    CREATE table FROM structure
    CREATE table

Makes a new table and opens it, in place of the one that was open. If there is a file with that name already, the program stops: test with `FILE()`.

| Type | |
|---|---|
| `C(length)` | a text of 1 to 254 characters |
| `N(length, decimals)` | a number, at most 10 places, the point and the minus sign included |
| `D` | a date |
| `L` | yes or no |

At most 32 fields, and 512 characters a record.

`FROM` reads the fields from a table that `COPY STRUCTURE EXTENDED` made, or that your program filled in; `CREATE table` alone makes an empty table for that. (`CREATE TABLE` with a
list isn't in Clipper.)

```ketch
CREATE TABLE tools (code C(6), price N(8, 2), since D, active L)
? FCOUNT(), LASTREC()
```
```output
         4          0
```

### DECLARE

    DECLARE name[n] [, name[n] ...]

Makes arrays: rows of n variables, `name[1]` to `name[n]`. They are private: this procedure and those it calls can use them. `LOCAL`, `STATIC` and `PUBLIC`
can make arrays too. The elements have no value at first. All variables and elements together: 207.

```ketch
DECLARE part[3]
part[1] = "bow"
part[2] = "mast"
part[3] = "stern"
FOR i = 1 TO LEN(part)
   ?? part[i] + " "
NEXT
```
```output
bow mast stern
```

### DELETE

    DELETE [scope]

Marks the current record, or those of the [scope](#scope), as deleted. It stays in the table until `PACK`; `RECALL` takes the mark off. After
`SET DELETED ON` such records are passed over.

```ketch
USE customer
DELETE ALL FOR city = "Lyon"
COUNT TO n FOR DELETED()
? n, LASTREC()
PACK
? LASTREC()
```
```output
         2         40
        38
```

### DO

    DO name [WITH value, value ...]

Calls a procedure. If it isn't in the program, the compiler takes the file `name.prg`, which is loaded from the disk when it is called.

A variable alone (`WITH a`) is handed over itself: the procedure can change it. A calculation, or a variable between brackets (`WITH (a)`), gives a copy. An array is always
the array itself.

```ketch
a = 5
DO Double WITH a
? a
DO Double WITH (a)
? a

PROCEDURE Double(n)
   n = n * 2
RETURN
```
```output
        10
        10
```

### DO CASE

    DO CASE
    CASE condition
       statements
    [CASE condition ...]
    [OTHERWISE
       statements]
    ENDCASE

Does the statements of the first case that is true, and no other. `OTHERWISE`: if none is. `END` is good too in place of `ENDCASE`.

```ketch
points = 75
DO CASE
CASE points >= 90
   ? "Very good"
CASE points >= 60
   ? "Good"
OTHERWISE
   ? "Once more"
ENDCASE
```
```output
Good
```

### DO WHILE

    DO WHILE condition
       statements
       [LOOP]
       [EXIT]
    ENDDO

Repeats as long as the condition is true. It is looked at before each round. `END` is good too in place of `ENDDO`. `LOOP` goes on with the next round, `EXIT` leaves the loop.

```ketch
sum = 1
DO WHILE sum < 100
   sum = sum * 2
ENDDO
? sum
```
```output
       128
```

### EJECT

Goes to the next page on the printer, and to line 0. On a printer that is done with empty lines (a page has 66), in a file with a form feed.

### ERASE

    ERASE file
    DELETE FILE file

Deletes a file. The name must be complete: `ERASE old.dbf`. Nothing happens if there is no such file. It can't be a table or an index that is open.

### EXIT

Leaves the `DO WHILE` or `FOR` around it.

See the example at [LOOP](#loop).

### EXTERNAL

    EXTERNAL name [, name ...]

These functions are in files of their own, and are only called in the text of a [macro](#macros), where the compiler can't see them. This tells it to put them on the disk.

### FOR

    FOR name = first TO last [STEP n]
       statements
    NEXT

Repeats with a counter. `STEP` can be negative or have decimals. After the loop the counter is past the last value. `LOOP` and `EXIT` work as in `DO WHILE`.

```ketch
FOR i = 10 TO 0 STEP -5
   ?? i
NEXT
? "then", i
```
```output
        10         5         0
then         -5
```

### FUNCTION

    FUNCTION name[(name, name ...)]
       statements
    RETURN value

Begins a function of your own: call it with `name(...)` in a value, or alone on a line. The names between brackets are the
parameters, and `LOCAL`. The caller gives copies, unless there is `@` in front: `f(@total)`.

```ketch
? Initials("Anna", "Smith")

FUNCTION Initials(first, last)
LOCAL c := LEFT(first, 1)
RETURN c + "." + LEFT(last, 1) + "."
```
```output
A.S.
```

### GO

    GO n
    GO TOP
    GO BOTTOM

To record number n, the first one or the last one. With an index, `TOP` and `BOTTOM` are those of the index. `GO n` also goes to a record that a filter hides. `GOTO` is the same.

A number that isn't there brings the table to its end: `EOF()` is `.T.`

### IF

    IF condition
       statements
    [ELSEIF condition
       statements ...]
    [ELSE
       statements]
    ENDIF

Does the statements behind the first condition that is true; behind `ELSE` if none is. There can be an `IF` inside an `IF`. `END` is good too in place of `ENDIF`, and words behind it don't matter: `ENDIF new customer`. For a value instead of statements there is
[IIF()](#iifcondition-a-b).

```ketch
stock = 3
IF stock = 0
   ? "Sold out"
ELSEIF stock < 5
   ? "Order some"
ELSE
   ? "Enough"
ENDIF
```
```output
Order some
```

### INDEX ON

    INDEX ON UPPER(textfield) TO name
    INDEX ON numberfield TO name
    INDEX ON datefield TO name

Makes an index, a file NAME.64X with the order of a field, and opens it. The table is then in that order, and `SEEK` can find values. A text field needs `UPPER()`: the order is that of the
capitals. The first 10 characters decide. One index at a time for each table. The key can be in a text: `INDEX ON &k TO name`, where k has the name of a field, or `UPPER(field)` or `DTOS(field)`.

It reads the whole table. The next time, `SET INDEX TO name` is quicker.

```ketch
USE orders
INDEX ON amount TO amounts
GO BOTTOM
? "The biggest:", name, amount
```
```output
The biggest: Smith                   893.58
```

### KEYBOARD

    KEYBOARD text

Presses the keys in the text, at most 80, as if the user did it. Keys that weren't used yet are forgotten. Special keys with `CHR()` and their number: see [Keys](#keys).

```ketch
KEYBOARD "ab"
? CHR(INKEY()), CHR(INKEY())
```
```output
a b
```

### LOCAL

    LOCAL name [:= value] [, name[n] ...]

Makes variables that only this procedure can see. Every call has new ones, and they are gone when it ends. Declare them before you use them. (From Clipper 5.)

They can't be used in `SET FILTER` and `SET RELATION`, and a text for a macro can't have their name in it.

```ketch
total = 50
? Add(1, 2), total

FUNCTION Add(a, b)
LOCAL total := a + b                    && the total of the caller stays 50
RETURN total
```
```output
         3         50
```

### LOCATE

    LOCATE [scope] FOR condition

Goes to the first record for which the condition is true, looking at one after another. `FOUND()` tells if there is one; if not, the table is at
`EOF()`. `CONTINUE` finds the next. It needs no index; for a big table `SEEK` is much quicker.

```ketch
USE customer
LOCATE FOR country = "Ireland"
DO WHILE FOUND()
   ? lastname, city
   CONTINUE
ENDDO
```
```output
O'Brien          Dublin
Murphy           Cork
```

### LOOP

Goes on with the next round of the `DO WHILE` or `FOR` around it.

`EXIT` leaves it. In a loop inside a loop both are about the inner one.

```ketch
FOR i = 1 TO 10
   IF i % 2 = 0
      LOOP                              && not the even ones
   ENDIF
   IF i > 7
      EXIT                              && and enough at 7
   ENDIF
   ?? i
NEXT
```
```output
         1         3         5         7
```

### MENU TO

    MENU TO name

Lets the user choose one of the `PROMPT`s on the screen, with the cursor keys and RETURN, or with the first letter or figure; in `"(C)ustomers"` that is the C. *name* becomes 1 for the first one, 2 for the
second; 0 with RUN/STOP. If it has a number already, the menu begins at that choice.

```ketch
LOCAL choice := 1
@ 5, 30 PROMPT "Yes"
@ 6, 30 PROMPT "No"
MENU TO choice
```

### PACK

Takes the records out of the table that are marked with `DELETE`. The whole file is written again, so there must be room for a second copy on the disk. The records get
new numbers; the index is made again.

Afterwards the first record is the current one. See the example at [DELETE](#delete).

### PARAMETERS

    PARAMETERS name [, name ...]

The names for what the caller gives, as Summer '87 has it: these are private and not local. Shorter: put them behind the name of the procedure.

Put it at the top of the procedure. What the caller doesn't give has no value: test it with `PCOUNT()`. In the main program there can be one: the text of [RUN](#run).

```ketch
DO Show WITH "Smith"

PROCEDURE Show
PARAMETERS name, city
? name, PCOUNT()
RETURN
```
```output
Smith          1
```

### PRIVATE

    PRIVATE name [:= value] [, name[n] ...]

Makes variables for this procedure and those it calls. One with the same name that the caller has is hidden meanwhile. A variable that isn't declared at all is private too.

```ketch
colour = "red"
DO Outer
? "main:", colour

PROCEDURE Outer
PRIVATE colour := "blue"
DO Inner
RETURN

PROCEDURE Inner
? "inner:", colour                      && that of Outer, which called this
RETURN
```
```output
inner: blue
main: red
```

### PROCEDURE

    PROCEDURE name[(name, name ...)]
       statements
    RETURN

Begins a procedure; call it with `DO name`. The names between brackets are the parameters, and `LOCAL`.

A procedure can be called before the place where it stands. Two in one program can't have the same name, and the first 10 characters count.

```ketch
DO Line WITH "=", 20
DO Line WITH "-"

PROCEDURE Line(sign, n)
IF PCOUNT() < 2
   n = 10
ENDIF
? REPLICATE(sign, n)
RETURN
```
```output
====================
----------
```

### PUBLIC

    PUBLIC name [:= value] [, name[n] ...]

Makes variables for the whole program, until it ends. The first value is `.F.`; only a variable with the name `clipper` begins with `.T.`, as in Clipper, so that a program for dBASE too can see what it runs in.

```ketch
DO Settings
? firm, rate

PROCEDURE Settings
PUBLIC firm := "Sailmakers", rate := 15
RETURN
```
```output
Sailmakers         15
```

### QUIT

Ends the program. All tables are saved and closed.

### READ

Lets the user fill in the fields that `GET` has put on the screen. Afterwards `LASTKEY()` tells how the user left it: 27 is RUN/STOP. See [Keys](#keys).

The fields are filled in one after another, in the order of the `GET`s. A text is typed over what is there; in a number or a date the first key begins a new value. Each value is checked with `RANGE` and `VALID` when the
user leaves the field. Afterwards the `GET`s are forgotten: for another round, write them again.

The usual form to change a record works on variables, and only writes when the user didn't stop:

```ketch
USE customer
LOCAL n := lastname, c := city
@ 5, 5 SAY "Name" GET n PICTURE "@!" VALID .NOT. EMPTY(n)
@ 6, 5 SAY "City" GET c
READ
IF LASTKEY() <> 27 .AND. UPDATED()
   REPLACE lastname WITH n, city WITH c
   COMMIT
ENDIF
```

### RECALL

    RECALL [scope]

Takes the mark of `DELETE` off.

Without a scope: only that of the current record; `RECALL ALL` for all. After `PACK` or `ZAP` there is nothing left to take back.

### REINDEX

Makes the open index again. Needed when the table was changed without its index.

### RENAME

    RENAME file TO file

Gives a file another name. Both must be complete: `RENAME old.dbf TO new.dbf`. The file must not be open.

### REPLACE

    REPLACE [scope] field WITH value [, field WITH value ...]

Changes fields of the current record, or of all records of the [scope](#scope). A text is cut off or filled with blanks; a number that doesn't fit stops the program. It can be a field of another
table: `REPLACE customer->balance WITH 0`, or a macro: `REPLACE &f WITH x`.

If the field has the open index, use `SET ORDER TO 0` before a `REPLACE` for many records.

```ketch
USE customer
REPLACE ALL balance WITH balance * 1.1 FOR country = "Canada" .AND. balance > 0
SUM balance TO total FOR country = "Canada"
? total
```
```output
       411.40
```

### RESTORE SCREEN

    RESTORE SCREEN [FROM name]

Puts back what [SAVE SCREEN](#save-screen) has kept. It can be done more than once.

### RETURN

    RETURN [value]

Back to the caller; from a function with a value. At the end of a procedure it can be left out. In the main program it ends the program.

`RETURN` in the middle of a procedure is allowed: the rest is skipped. Its `LOCAL` and `PRIVATE` variables are gone then.

### RUN

    RUN program [WITH text]
    RUN (value) [WITH text]
    RUN &name [WITH text]

Ends this program and starts another Ketch program on the same disk. All tables are saved and closed first. It doesn't come back: the other program can use `RUN` to start this one again,
which then begins at its first line. The `text` goes to the first name behind `PARAMETERS` at the beginning of the other program; `PCOUNT()` is then 1.

`guess.prg`:

```ketch
PARAMETERS back
? "Let's play"
IF PCOUNT() > 0
   RUN (back)
ENDIF
```

`menu.prg`:

```ketch
WAIT "Press a key to play"
RUN guess WITH "menu"
```

The other program must be there as `guess.kr`. The compiler makes that file. With all programs behind `-d` they come on one disk: `ketch.py menu.prg -d guess.prg customer.dbf`. In Clipper `RUN`
gives a command to DOS, and does come back.

### SAVE SCREEN

    SAVE SCREEN [TO name]

Keeps what is on the screen, with its colours, until `RESTORE SCREEN`. Without a name there is one place for the whole program. With `TO name` the variable gets it, until the procedure ends that did `SAVE SCREEN`: more screens can be
kept that way.

**It takes memory.** A screen is kept as characters: some 1 KB if it has few words, up to 2.5 KB if it is full. So with a table open there is often no room, and the program stops with "out of memory". For a window, use
[SAVESCREEN()](#savescreentop-left-bottom-right), which only keeps that part. It takes about 3 seconds for a full screen, and 1.6 to put it back.

Only characters are kept: lines and points of `LINE()` and `PLOT()` become blanks.

```ketch
@ 10, 10 SAY "The first screen"
SAVE SCREEN
CLEAR
@ 12, 20 SAY "Some help"
WAIT ""
RESTORE SCREEN
```

### SEEK

    SEEK value

Finds a value in the open index, and goes to that record. For a text the first letters are enough. `FOUND()` tells if it worked; if not, the table is at `EOF()`, or
after `SET SOFTSEEK ON` at the next one in the order. In an index on `UPPER()` look for capitals.

```ketch
USE customer
INDEX ON UPPER(lastname) TO custname
SEEK "OBR"
? FOUND(), EOF()
SEEK UPPER("smi")
? FOUND(), TRIM(lastname), city
```
```output
.F. .T.
.T. Smith Auckland
```

### SELECT

    SELECT n
    SELECT alias
    SELECT &name
    SELECT (value)

Chooses the work area that everything after it works with: 1 to 6, or the name of the table that is open there. `SELECT 0`: one that is free. The number or name can also be calculated: `SELECT (old)`. Each area has its own table,
index, filter and current record.

```ketch
USE customer
SELECT 2
USE orders
GO 3
SELECT customer
? SELECT(), lastname, orders->number
```
```output
         1 Smith                  2003
```

### SET COLOR

    SET COLOR TO [text/background [, text/background of a GET [, border]]]
    SET COLOR TO (value)
    SET COLOR TO &name

The colours of what is written from here on, with the letters of Clipper. Without anything: white on blue, as at the start.

| | | with + |
|---|---|---|
| `N` | black | dark grey |
| `B` | blue | light blue |
| `G` | green | light green |
| `BG` | cyan | cyan |
| `R` | red | light red |
| `RB` | purple | purple |
| `GR` | brown | yellow |
| `W` | light grey | white |

`SET COLOR TO W+/B, N/W, B`: white on blue, fields black on light grey, a blue border. Without a border in it, `SET COLOR` leaves the border as it is. `I` alone is black on light grey: turned round. The letters can also be in a text: `SET COLOR TO (c)`. `CLEAR` gives the whole screen
these colours, and `@ ... CLEAR TO` a part of it.

The C64 has one pair of colours for two characters: an even column and the one behind it. So begin a text with another colour at an even column.

```ketch
SET COLOR TO W+/B
CLEAR
SET COLOR TO R+/B
@ 10, 10 SAY "Not paid yet"
SET COLOR TO
```

### SET CONFIRM and others

    SET CONFIRM ON
    SET BELL | SCOREBOARD | EXCLUSIVE  ON | OFF
    SET ESCAPE | INTENSITY | CENTURY | WRAP  ON
    SET DELIMITERS | UNIQUE | FIXED | ALTERNATE  OFF
    SET TYPEAHEAD TO n

For programs that were written for Clipper: these do nothing, because it is what the C64 does anyway. The other way round, such as `SET CONFIRM OFF`, the compiler says that it isn't there.

### SET CONSOLE

    SET CONSOLE ON | OFF

`OFF`: `?` doesn't show anything on the screen, for example while it prints.

### SET CURSOR

    SET CURSOR ON | OFF

`OFF`: no cursor is shown in a form.

### SET DATE

    SET DATE BRITISH | FRENCH | AMERICAN | ANSI

How dates are shown and typed: DD/MM/YYYY (the first two, and at the start), MM/DD/YYYY, or YYYY-MM-DD.

```ketch
d = CTOD("26/12/2026")
SET DATE AMERICAN
? d
SET DATE ANSI
? d
```
```output
12/26/2026
2026-12-26
```

### SET DELETED

    SET DELETED ON | OFF

`ON`: records that are marked as deleted are passed over. At the start it is `OFF`.

```ketch
USE customer
DELETE                                  && record 1
SET DELETED ON
GO TOP
? RECNO()
```
```output
         2
```

### SET DEVICE

    SET DEVICE TO PRINT | SCREEN

Where `@ ... SAY` goes. On paper, line 0 to 65 and column 0 to 79 are a page; a line above the last one begins a new page. `GET` does nothing meanwhile.

### SET EXACT

    SET EXACT ON | OFF

How `=` compares texts. `OFF`, at the start: `"Smith" = "Sm"` is true, because only as many characters are compared as the right side has. `ON`: both must be the same, but
for blanks at the end.

`==` always compares exactly, blanks too. Mind an empty text on the right: `name = ""` is always true with `OFF`. Use `EMPTY(name)`.

```ketch
? "Smith" = "Sm", "Smith" = "", "Smith" == "Sm"
SET EXACT ON
? "Smith" = "Sm", "Smith  " = "Smith"
```
```output
.T. .T. .F.
.F. .T.
```

### SET FILTER

    SET FILTER TO [condition]

From now on only the records are seen for which the condition is true. Without a condition: all of them again. The current record stays where it is until the next move,
so use `GO TOP`. It is calculated for every record: `SEEK` with an index is quicker. `LOCAL` variables can't be used in it.

`SET FILTER TO &f`: the condition is in the text `f`. See [Macros](#macros).

```ketch
USE customer
SET FILTER TO country = "Canada"
GO TOP
DO WHILE .NOT. EOF()
   ? lastname, city
   SKIP
ENDDO
```
```output
Tremblay         Montreal
Williams         Toronto
```

### SET INDEX

    SET INDEX TO [name]

Opens an index that is on the disk already. If it doesn't fit the table any more, it is made again. Without a name: closes the index.

### SET KEY

    SET KEY number TO [procedure]

Calls the procedure each time this key is pressed in a `READ`, `MENU TO`, `WAIT` or `ACCEPT` (not for `INKEY()`). Without a procedure the key is normal again.
At most 24 keys; for their numbers see [Keys](#keys).

F1 is there from the start, as in Clipper: a `PROCEDURE Help` with (at least) three parameters is called by it without a `SET KEY`. `SET KEY 28 TO` switches that off.

The procedure can have `PARAMETERS`: it gets an empty text, 0, and the name of the field (`READVAR()`). Clipper gives the procedure and the line in the first two.
In a `READ` the variable already has what was typed, and if the procedure changes it, the form shows that. The procedure must not have a `READ` or a menu of its own: that
would end the first.

```ketch
SET KEY 28 TO Help
name = SPACE(20)
@ 5, 5 SAY "Name" GET name
READ

PROCEDURE Help
PARAMETERS program, line, field
@ 23, 0 SAY "Help for " + field
RETURN
```

### SET MESSAGE

    SET MESSAGE TO [line [CENTER]]

The line for the messages of a menu, 1 to 24, with `CENTER` in the middle of it. Without a line, or 0: no messages, as at the start. That line is made empty each time.

```ketch
LOCAL choice := 1
SET MESSAGE TO 24
@ 5, 30 PROMPT "Customers" MESSAGE "Look at a customer, or change one"
@ 6, 30 PROMPT "Stop     " MESSAGE "Back to BASIC"
MENU TO choice
```

A menu with messages is written in Ketch, in a part that is loaded from the disk. So without messages a menu needs no disk.

### SET ORDER

    SET ORDER TO 0 | 1

0: the order of the file, 1: that of the index. The index stays open, and follows changes. A loop over a big table is much faster in the order of the file.

```ketch
USE customer
INDEX ON UPPER(lastname) TO custname
GO TOP
? "By name:", lastname
SET ORDER TO 0
GO TOP
? "In the file:", lastname
```
```output
By name: Adams
In the file: Smith
```

### SET PRINT

    SET PRINT ON | OFF

`ON`: what `?` and `??` show is printed as well.

### SET PRINTER

    SET PRINTER TO name
    SET PRINTER TO [LPT1 | LPT2]

With a name: what is printed goes to a text file on the disk, with `.PRN` behind its name if it has no ending. An old one is replaced. Without a name: the file is closed, and it is the printer
again, device 4 (`LPT1`) or 5 (`LPT2`).

```ketch
SET PRINTER TO list                     && to the file LIST.PRN
SET PRINT ON
? "Name of the customer"
SET PRINT OFF
SET PRINTER TO                          && closes the file
```

### SET PROCEDURE

    SET PROCEDURE TO name

In the main program: adds the procedures and functions of `name.prg` to those that are always in memory.

### SET RELATION

    SET RELATION TO [value INTO alias [, value INTO alias ...]] [ADDITIVE]

Another open table follows this one: for every record of this table, the other is at the record that belongs to it. The value is looked for in its index, as `SEEK` does; without an
index it must be the number of a record. If nothing is found the other table is at its end, and its fields are empty.

The alias is a name, or the number of the area. The value can't have `LOCAL` variables in it. `SET RELATION TO` alone ends all relations of this table; with `ADDITIVE` the ones there are stay.
A table can follow only one other, but that one can follow a third.

The other table is moved when it is used (`alias->field`, or `SELECT alias`), if this table is at another record by then.

```ketch
USE customer
INDEX ON UPPER(lastname) TO custname
SELECT 2
USE orders
SET RELATION TO UPPER(name) INTO customer
GO 3
? number, name, customer->city
SKIP
? number, name, customer->city
```
```output
      2003 Smith            Auckland
      2004 Dubois           Lyon
```

### SET SOFTSEEK

    SET SOFTSEEK ON | OFF

`ON`: a `SEEK` that finds nothing stops at the next one in the order, instead of `EOF()`.

```ketch
USE customer
INDEX ON UPPER(lastname) TO custname
SET SOFTSEEK ON
SEEK "MB"
? FOUND(), lastname
```
```output
.F. Murphy
```

### SKIP

    SKIP [n]

n records further, or back if n is negative; without a number 1. After the last one the table is at `EOF()`.

```ketch
USE customer
SKIP 3
? RECNO()
SKIP -1
? RECNO()
```
```output
         4
         3
```

### STATIC

    STATIC name [:= value] [, name[n] ...]

Makes variables that only this procedure can see, but that keep their value between calls. The first value is given only once. (From Clipper 5.)

```ketch
? Next(), Next(), Next()

FUNCTION Next
STATIC n := 100
n = n + 1
RETURN n
```
```output
       101        102        103
```

### STORE

    STORE value TO name [, name ...]

Gives several variables the same value.

```ketch
STORE 0 TO n, total
? n, total
```
```output
         0          0
```

### SUM

    SUM value [, value ...] TO name [, name ...] [scope]

Adds up over all records, or those of the [scope](#scope). More totals in one go are quicker than one after another; 1 as a value counts.

```ketch
USE orders
SUM 1, amount, IIF(paid, 0, amount) TO n, all, open
? n, all, open
```
```output
        24      10789.58       6189.03
```

### TEXT

    TEXT
       lines
    ENDTEXT

Shows the lines as they are, each on a new line. `&name` in them is replaced, as in every text.

```ketch
name = "Mrs Smith"
TEXT
Dear &name,

   Your boat is ready.
ENDTEXT
```
```output
Dear Mrs Smith,

   Your boat is ready.
```

### USE

    USE name [INDEX name] [ALIAS name]
    USE (expression)
    USE

Opens a table in the selected work area, at its first record; the one that was open there is closed. The alias is the name of the file, or another name for `name->field`. `USE` alone closes the
table. The name can come from a variable: `USE (file)` or `USE &file`.

### WAIT

    WAIT [text] [TO name]

Shows a text and waits for a key; without a text "Press any key to continue...". `LASTKEY()` is the number of the key. With `TO` its character goes to *name*.

```ketch
WAIT "Delete this one? (Y/N) " TO answer
IF UPPER(answer) = "Y"
   ? "Gone"
ENDIF
```

### ZAP

Takes all records out of the table, for good. It doesn't ask. Much faster than `DELETE ALL` and `PACK`.

---

# Scope

Many statements work on more than one record. Which ones?

| | |
|---|---|
| `ALL` | all records |
| `NEXT n` | n records, from the current one on |
| `REST` | from the current one to the end |
| `RECORD n` | only record n |
| `FOR condition` | those for which it is true |
| `WHILE condition` | from the current one on, until it is false for the first time |

`FOR` and `WHILE` can be used with the others. Without a scope `COUNT`, `SUM`, `AVERAGE` and `LOCATE` take all records, and `REPLACE`, `DELETE` and `RECALL` only the current one.
After a statement that goes through the whole table, it is at `EOF()`.

---

# Functions

The example shows what comes out.

### ABS(number)

The number without its minus sign.

```ketch
? ABS(-3.5)
```
```output
         3.5
```

### ACHOICE(top, left, bottom, right, array [, can [, function [, first [, line]]]])

A list to choose from, in that part of the screen. Gives the number of the element, or 0 if the user left with RUN/STOP or cursor left or right. The list ends at the first
empty element. If it is longer than the place for it, it turns the page.

```ketch
DECLARE town[3]
town[1] = "Auckland"
town[2] = "Dunedin"
town[3] = "Napier"
@ 4, 9 TO 8, 21
n = ACHOICE(5, 10, 7, 20, town)
IF n > 0
   ? town[n]
ENDIF
```

| Key | |
|---|---|
| cursor up, down | the one before, the next one |
| `+`, `-` | a page further, or back |
| CLR/HOME, SHIFT + CLR/HOME | the first, the last |
| a letter | the next one that begins with it, or with it in brackets: `"(C)opy"` |
| RETURN | this one |

- **can**: `.F.` or `.T.` for the whole list, or an array with `.T.` for each element that can be chosen.
- **function**: the name of a function of your own, between quotes (`"Keys"`, or `""` for none). It is called with three values: what happened, the element, and the line of the
  list, from 0.
- **first**, **line**: the element to begin with, and on which line of the list, from 0.

| What happened | | The function gives | |
|---|---|---|---|
| 0 | nothing: no key is waiting | 0 | leave: `ACHOICE()` gives 0 |
| 1, 2 | the user tried to go past the first or the last one | 1 | choose this one |
| 3 | another key: see `LASTKEY()` | 2 | go on |
| 4 | nothing can be chosen | 3 | go to the next one with the letter that was pressed |

With a function only the cursor keys up and down, `+` and `-` still work by themselves: all others, RETURN and RUN/STOP too, go to the function.

### ACOPY(from, to [, first [, n [, place]]])

Copies elements of one array to another: n of them, beginning with `first`, to `place` in the other. What doesn't fit is left out.

```ketch
DECLARE a[3], b[5]
AFILL(a, "x")
AFILL(b, "-")
ACOPY(a, b, 1, 2, 4)                    && two elements, to place 4
? b[1], b[2], b[3], b[4], b[5]
```
```output
- - - x x
```

### ADEL(array, n)

Takes element n out. The ones behind it move up; the last one has no value any more.

The array stays as long as it is.

```ketch
DECLARE a[3]
a[1] = "one"
a[2] = "two"
a[3] = "three"
ADEL(a, 1)
? a[1], a[2], VALTYPE(a[3])
```
```output
two three U
```

### ADIR([pattern [, array]])

How many files on the disk have such a name. In the pattern `*` stands for any characters, or none, and `?` for one: `*.DBF`, `CUST*`, `INV??.DBF`. `*.*`, or no pattern, means all files. With an array, the names go into it,
as far as there is room; use `ASORT()` to put them in order. (Clipper can also give sizes and dates: the C64 can't.)

```ketch
DECLARE names[10]
n = ADIR("*.DBF", names)
ASORT(names, 1, n)
? n, names[1], names[2]
```
```output
         3 CUSTOMER.DBF ORDERS.DBF
```

### AFIELDS(names [, types [, lengths [, decimals]]])

Puts what is in the table into arrays: the names of the fields, their types (`C`, `N`, `D`, `L`), lengths and decimals. Gives the number of fields. Make the arrays big enough first.

```ketch
USE orders
DECLARE f[32], t[32], s[32]
FOR i = 1 TO AFIELDS(f, t, s)
   ? f[i], t[i], s[i]
NEXT
```
```output
NUMBER N          6
NAME C         16
DAY D          8
AMOUNT N          9
PAID L          1
```

### AFILL(array, value [, first [, n]])

Gives all elements a value, or n of them from `first` on.

### AINS(array, n)

Makes room for a new element n. The ones behind it move down; the last one is lost.

The new one has no value yet: give it one.

```ketch
DECLARE a[3]
AFILL(a, "old")
AINS(a, 2)
a[2] = "new"
? a[1], a[2], a[3]
```
```output
old new old
```

### ALIAS([area])

The alias of the table in this work area, 1 to 6, or in the selected one. An empty text if there is none, also after `USE (name)` without `ALIAS`.

```ketch
USE customer
SELECT 2
USE orders ALIAS bills
? ALIAS(), ALIAS(1)
old = ALIAS(1)
SELECT &old
? lastname
```
```output
BILLS CUSTOMER
Smith
```

### ALLTRIM(text)

Without the blanks in front and at the end.

```ketch
? "[" + ALLTRIM("  Ketch ") + "]"
```
```output
[Ketch]
```

### ASC(text)

The code of the first character.

```ketch
? ASC("A")
```
```output
        65
```

0 for an empty text. `CHR()` is the other way round.

### ASCAN(array, value [, first [, n]])

The number of the first element with this value, or 0. Texts are compared as `=` does: the first letters can be enough.

### ASORT(array [, first [, n]])

Puts the elements in order, the smallest first. They must be of the same kind.

```ketch
DECLARE a[4]
a[1] = 7
a[2] = 3
a[3] = 9
a[4] = 1
ASORT(a)
? a[1], a[2], a[3], a[4]
? "Place of 7:", ASCAN(a, 7)
```
```output
         1          3          7          9
Place of 7:          3
```

### AT(what, text)

Where the first text begins in the second; 0 if it isn't in it.

```ketch
? AT("t", "Ketch")
? AT("x", "Ketch")
```
```output
         3
         0
```

### BOF()

`.T.` after `SKIP -1` at the first record.

The table then stays at the first record.

```ketch
USE customer
SKIP -1
? BOF(), RECNO()
```
```output
.T.          1
```

### CDOW(date)

The name of the day.

### CMONTH(date)

The name of the month.

```ketch
? CDOW(CTOD("26/12/2026")), CMONTH(CTOD("26/12/2026"))
```
```output
Saturday December
```

### CHR(number)

The character with this code. `CHR(13)` is RETURN.

Ketch has the characters of the PC (code page 437), as Clipper had, not those of PETSCII. So there are lines and blocks to draw with, from `CHR(176)` to `CHR(223)`. They can also stand in
the source as they are: `@ 5, 10 SAY "░▒▓█ ▄▀ ┌─┐"`. See [Graphics and sound](#graphics-and-sound). A bigger coloured block is quicker with `SET COLOR` and `@ ... CLEAR TO`. The signs below 32, such as the hearts and arrows, are not there.

```ketch
? CHR(75)
```
```output
K
```

### COL()

The column of the cursor, 0 to 79.

### CTOD(text)

Makes a date of a text, written as `SET DATE` says. The year can have two digits: 30 to 99 are 1930 to 1999, 00 to 29 are 2000 to 2029. A date that can't exist gives an empty one.

```ketch
? CTOD("25/12/2026") + 1
? EMPTY(CTOD("31/02/2026"))
```
```output
26/12/2026
.T.
```

### DATE([date])

The date of today. A C64 doesn't know that, so it is empty until a program sets it: `DATE(date)`. Then every program knows it that is started with `RUN`, until the C64 is switched off. (In Clipper it
comes from the PC.)

```ketch
IF EMPTY(DATE())
   DATE(CTOD("26/12/2026"))             && ask the user here
ENDIF
? DATE(), DATE() + 30
```
```output
26/12/2026 25/01/2027
```

### DAY(date)

The day of the month.

```ketch
? DAY(CTOD("25/12/2026"))
```
```output
        25
```

### DBEDIT([top, left, bottom, right [, columns [, function [, pictures [, headings]]]]])

Shows the records of the table as a list, in that part of the screen or all of it. The user goes through it with the cursor; afterwards the table is at the chosen
record. The index, `SET FILTER` and `SET DELETED` count.

```ketch
USE customer
DECLARE c[3], h[3]
c[1] = "lastname"
c[2] = "city"
c[3] = "balance"
h[1] = "Name"
h[2] = "Town"
h[3] = "To pay"
DBEDIT(3, 0, 22, 79, c, "", "", h)
IF LASTKEY() = 13
   ? "You chose", lastname
ENDIF
```

| Key | |
|---|---|
| cursor keys | another record, another column |
| `+`, `-` | a page further, or back |
| CLR/HOME, SHIFT + CLR/HOME | the first, the last record |
| RETURN, RUN/STOP | leave |

- **columns**: an array with the names of fields, up to the first empty element. `"customer->city"` is a field of another table, for `SET RELATION`. Without it: all fields. A whole expression
  can't be a column.
- **pictures**: an array with a [picture](#picture) for each column, or one text for all.
- **headings**: an array with what is above the columns. Without it: the names of the fields.
- Clipper has four more, for the lines and the footings. They can be there, but the lines are always the same here, and there are no footings.
- **function**: the name of a function of your own, between quotes (`"Edit"`, or `""` for none). It is called with two values: what happened, and the number of the column.
  `ROW()` and `COL()` are then the place on the screen.

| What happened | | The function gives | |
|---|---|---|---|
| 0 | nothing: no key is waiting | 0 | leave |
| 1, 2 | the user tried to go past the first or the last record | 1 | go on |
| 3 | there are no records | 2 | show all of it again |
| 4 | another key: see `LASTKEY()` | 3 | append mode: see below |

`DBEDIT()` is written in Ketch and has variables of its own: `_from`, `_head`, `_n`, `_name`, `_pic`, `_to`, `_w`, `_x`, `_y`. In your function, and in a `SET FILTER` that it sets, don't use `PUBLIC`
or `PRIVATE` variables with these names: you would get those of `DBEDIT()`.

With such a function the list can also be changed. The keys that move still work by themselves; all others, RETURN and RUN/STOP too, go to the function:

```ketch
USE customer
DBEDIT(0, 0, 24, 79, "", "Edit")

FUNCTION Edit(what, column)
LOCAL f := FIELD(column)
IF what = 4
   DO CASE
   CASE LASTKEY() = 27
      RETURN 0
   CASE LASTKEY() = 13
      @ ROW(), COL() GET &f
      READ
   ENDCASE
ENDIF
RETURN 1
```

**Append mode.** When the function gives 3, there is an empty line behind the last record, and the table is at `EOF()`. In that line all keys go to the function: those that go down as 2, those that go up as 1, the others as 4. It must do the
`APPEND BLANK` itself, when something is filled in. In append mode:

- 3 while the line is still empty ends it; 3 after an `APPEND BLANK` gives the next empty line.
- 2 ends it, and shows the list again, with the new records in their place.

The function has to remember if it is in append mode. Cursor down past the last record adds one here:

```ketch
adding = .F.
USE orders
DBEDIT(0, 0, 24, 79, "", "Edit")

FUNCTION Edit(what, column)
LOCAL f := FIELD(column), v
DO CASE
CASE what = 1 .AND. adding
   adding = .F.
   RETURN IIF(EOF(), 3, 2)              && nothing was added, or something was
CASE (what = 2 .OR. what = 3) .AND. LASTKEY() = 24 .AND. .NOT. (adding .AND. EOF())
   adding = .T.
   RETURN 3
CASE what = 4 .AND. LASTKEY() = 27
   RETURN 0
CASE what = 4 .AND. LASTKEY() = 13
   v = &f
   @ ROW(), COL() GET v
   READ
   IF LASTKEY() <> 27
      IF EOF()
         APPEND BLANK
      ENDIF
      REPLACE &f WITH v
   ENDIF
ENDCASE
RETURN 1
```

### DELETED()

Is the current record marked as deleted?

```ketch
USE customer
DELETE
? DELETED()
RECALL
? DELETED()
```
```output
.T.
.F.
```

### DOW(date)

The day of the week: 1 is Sunday, 7 Saturday. 0 for an empty date.

```ketch
? DOW(CTOD("25/12/2026"))
```
```output
         6
```

### DTOC(date)

The date as a text, as `SET DATE` says.

```ketch
? "On " + DTOC(CTOD("25/12/2026"))
```
```output
On 25/12/2026
```

### DTOS(date)

The date as YYYYMMDD: good for the order of texts.

```ketch
? DTOS(CTOD("25/12/2026"))
```
```output
20261225
```

### EMPTY(value)

`.T.` for a text of only blanks, 0, `.F.` and an empty date.

```ketch
? EMPTY("   ")
? EMPTY(5)
```
```output
.T.
.F.
```

### EOF()

Is the table past its last record?

There is no current record then: its fields are empty, and `RECNO()` is one more than `LASTREC()`. Also after a `SEEK` or `LOCATE` that finds nothing, and in an empty table.

```ketch
USE customer
GO BOTTOM
? EOF(), RECNO()
SKIP
? EOF(), RECNO()
```
```output
.F.         40
.T.         41
```

### ERROR()

The number of the last error that [BEGIN SEQUENCE](#begin-sequence) caught, or 0. 11 is an error of the drive.

All numbers are in [Messages](#messages).

```ketch
BEGIN SEQUENCE
   ? 5 / 0
RECOVER
   ? ERROR(), MESSAGE()
END
```
```output
         4 division by zero
```

### FCOUNT()

The number of fields of the selected table; 0 if none is open.

### FIELD(n)

The name of field n in capitals, or an empty text. `FIELDNAME()` is the same.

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

### FIELDDECI(n)

How many decimals field n has. (Not in Clipper itself.)

### FIELDSIZE(n)

How long field n is, or 0 if there is no such field. (Not in Clipper itself.)

```ketch
USE orders
? FIELD(4), FIELDSIZE(4), FIELDDECI(4)
```
```output
AMOUNT          9          2
```

### FILE(name)

Is this file on the disk? Without an ending it means `.DBF`. Looking takes a moment.

```ketch
? FILE("customer.dbf"), FILE("nothing.dbf")
```
```output
.T. .F.
```

### FOUND()

Did the last `SEEK`, `LOCATE` or `CONTINUE` in this work area find something?

```ketch
USE customer
LOCATE FOR city = "Lyon"
? FOUND()
LOCATE FOR city = "Atlantis"
? FOUND()
```
```output
.T.
.F.
```

### GLIDE(letters, columns, lines, step, bottom)

For games: moves a number of letters down, smoothly, all in one call. The first three are arrays of the same length. A letter is a small tile, two characters wide. (Not in Clipper.)

- **letters**: what is on the tiles, one character each.
- **columns**: where, 0 to 78, an even number.
- **lines**: how far down, in points: the screen has 200, and a line of text is 8 of them. Whole numbers. 0 means that there is no tile, and 1 is the top. `GLIDE()` adds *step* to all that are not 0.
- **step**: how many points further, at most 9. **bottom**: a tile that would come below this point disappears, and its number in *lines* becomes 0.

A tile has the colours that are there already, so give its column a colour first, with `SET COLOR` and `@ ... CLEAR TO`. To take a tile away, clear that part of the screen and make its line 0. Ten tiles take
some 12 thousandths of a second. `samples/letters` is an example.

```ketch
LOCAL letter[2], column[2], line[2]
SET COLOR TO GR+/N
CLEAR
letter[1] = "A"
letter[2] = "B"
column[1] = 10
column[2] = 20
line[1] = 1
line[2] = 40
DO WHILE line[1] > 0
   GLIDE(letter, column, line, 1, 100)
ENDDO
@ 20, 0 SAY "Both are down"
```

### HIT(a, b)

Do sprites a and b touch: do they have a point in the same place? 1 to 8. A sprite that is off, or outside of the screen, touches nothing. If one of the two is shown twice as big, only the rectangles of 24 by 21 (or 48 by 42) points count.

```ketch
SHAPE(1)
SHAPE(1, 1, "########")
SPRITE(1, 100, 50, 7)
SPRITE(2, 104, 50, 3)
? HIT(1, 2)
SPRITE(2, 108, 50)
? HIT(1, 2)
```
```output
.T.
.F.
```

### IIF(condition, a, b)

a if the condition is true, else b. Only that one is calculated. `IF()` is the same.

```ketch
? IIF(3 > 2, "yes", "no")
```
```output
yes
```

### INDEXKEY(n)

The key of the index as a text, as `INDEX ON` has it. 0 is the index that gives the order, 1 the open one, also after `SET ORDER TO 0`. An empty text if there is none.

```ketch
USE customer
INDEX ON UPPER(lastname) TO custname
? INDEXKEY(0)
SET ORDER TO 0
? "[" + INDEXKEY(0) + "]", INDEXKEY(1)
```
```output
UPPER(LASTNAME)
[] UPPER(LASTNAME)
```

### INKEY([seconds])

The number of a key that is pressed, or 0. `INKEY(0)` waits for one, `INKEY(5)` at most 5 seconds, `INKEY(0.5)` half a second. A part of a second must be written as a number: from a variable only the whole seconds
count, so with `t = 0.5`, `INKEY(t)` is `INKEY(0)`. See [Keys](#keys).

```ketch
? "Press a key to stop"
n = 0
DO WHILE INKEY() = 0
   n = n + 1
ENDDO
? "Counted to", n
```

### INDEXEXT()

The ending of an index file: `.64X`. (In Clipper it is `.NTX`.)

### INT(number)

The number without its decimals; it doesn't round.

```ketch
? INT(2.9)
? INT(-2.9)
```
```output
         2
        -2
```

### ISCOLOR()

Always `.T.`: the C64 has colours.

### ISPRINTER()

Is there a printer? `.T.` too when it prints to a file.

### JOY(port, what)

What a joystick does now. *port* is 1 or 2; most games use 2. **0** means the keys: W, A, S and D or the cursor keys, and the space bar for the button. More keys at the same time work too.

| what | gives |
|---|---|
| `"X"` | -1 left, 1 right, 0 none |
| `"Y"` | -1 up, 1 down, 0 none |
| `"F"` | `.T.` as long as the button is pressed |

```ketch
? JOY(2, "X"), JOY(2, "Y"), JOY(2, "F")
```
```output
         0          0 .F.
```

So `x = x + JOY(2, "X") * 4` moves something. Keys that are pressed are also remembered for `INKEY()`: use `CLEAR TYPEAHEAD` after the game. A joystick in port 1 types characters by itself, because it shares its wires with the keyboard.

### LASTKEY()

The number of the last key that was used. 27 is RUN/STOP, 13 RETURN.

For [READ](#read), menus, `WAIT`, `INKEY()`, `ACHOICE()` and `DBEDIT()`. Other numbers: see [Keys](#keys).

### LASTREC()

The number of records in the table, deleted ones included. `RECCOUNT()` is the same.

```ketch
USE customer
? LASTREC()
```
```output
        40
```

### LEFT(text, n)

The first n characters.

```ketch
? LEFT("Ketch", 3)
```
```output
Ket
```

The whole text if it is shorter.

### LEN(text or array)

The number of characters, or of elements.

```ketch
? LEN("Ketch")
```
```output
         5
```

### LINE(x1, y1, x2, y2 [, how])

Draws a line between two points of the screen, x 0 to 319 and y 0 to 199. What is outside of the screen isn't drawn; the numbers can be -4,096 to 4,095.

*how*: 1 draws, as without it; 0 takes the line away; 2 turns every point round, so that the same line once more takes it away again.

After a `SET COLOR` the line gets its colours. The C64 has two colours for each block of 8 by 8 points, so what else is in such a block changes with it. A line over the whole screen takes 70 thousandths of a second.

```ketch
CLEAR
LINE(0, 0, 319, 199)
LINE(0, 199, 319, 0)
```

### LOWER(text)

In small letters.

```ketch
? LOWER("Ketch")
```
```output
ketch
```

### LTRIM(text)

Without the blanks in front.

```ketch
? "no. " + LTRIM(STR(7))
```
```output
no. 7
```

### MAX(a, b)

The bigger of two numbers, or the later of two dates.

```ketch
? MAX(3, 7)
```
```output
         7
```

### MESSAGE()

What was wrong the last time that [BEGIN SEQUENCE](#begin-sequence) caught an error: the text that the program would have ended with.

### MIN(a, b)

The smaller of two numbers, or the earlier of two dates.

```ketch
? MIN(3, 7)
```
```output
         3
```

### MOD(a, b)

What is left after dividing. The sign is that of b; with `a % b` it is that of a. For numbers above 0 they are the same.

```ketch
? MOD(17, 5), 17 % 5
? MOD(-3, 2), -3 % 2
```
```output
         2          2
         1         -1
```

### MONTH(date)

The month, 1 to 12.

```ketch
? MONTH(CTOD("25/12/2026"))
```
```output
        12
```

### MOVESPRITE(x, y, dx, dy [, first])

For games: moves a number of sprites, all in one call. The first four are arrays of the same length. (Not in Clipper.)

- **x, y**: where the sprites are, as for [SPRITE()](#spriten--x-y--colour--picture--size). `MOVESPRITE()` changes them.
- **dx, dy**: how far each goes, in points: negative numbers to the left or up, 0 to stay.
- **first**: which sprite the first element is; without it 1. The next elements are the sprites behind it, up to 8.

It adds *dx* to *x* and *dy* to *y*, and puts the sprites there. That is `x[i] = x[i] + dx[i]`, the same for y, and `SPRITE(i, x[i], y[i])` for all of them, but much quicker: four sprites take 3 thousandths of a second in place of some 28.

Whole numbers only; for half points use `SPRITE()`. It doesn't switch sprites on: show them with `SPRITE()` first, with their colours and pictures. After the drive has worked, do that again. `samples/bounce.prg` is an example.

```ketch
LOCAL x[3], y[3], dx[3], dy[3], i
SHAPE(1)
SHAPE(1, 1, "########")
FOR i = 1 TO 3
   x[i] = i * 50
   y[i] = 20
   dx[i] = i - 2                        && one to the left, one stays there, one to the right
   dy[i] = 1
   SPRITE(i, x[i], y[i], i)
NEXT
FOR i = 1 TO 40
   MOVESPRITE(x, y, dx, dy)
NEXT
? x[1], x[2], x[3], y[1]
```
```output
        10        100        190         60
```

### NEXTKEY()

The number of the key that `INKEY()` will give, or 0. The key stays where it is.

### PCOL()

The column on the printed page.

### PCOUNT()

How many values the caller has given to this procedure or function.

```ketch
? Area(3, 4), Area(5)

FUNCTION Area(a, b)
RETURN IIF(PCOUNT() = 1, a * a, a * b)
```
```output
        12         25
```

### PEEK(address)

For who knows the C64: a byte of its memory. `PEEK(56320)` is the joystick in port 2. (Not in Clipper.)

### PLOT(x, y [, how])

Draws one point, as [LINE()](#linex1-y1-x2-y2--how) does. For more points in a row `LINE()` is much quicker.

```ketch
CLEAR
FOR i = 1 TO 100
   PLOT(RANDOM(320) - 1, RANDOM(200) - 1)
NEXT
```

### POKE(address, value)

Writes a byte in the memory of the C64. A wrong one can crash it. (Not in Clipper.)

### PROW()

The line on the printed page, from 0. `EJECT` sets it to 0.

```ketch
SET DEVICE TO PRINT
@ PROW() + 1, 0 SAY "The next line on the paper"
SET DEVICE TO SCREEN
```

### RANDOM(n)

A whole number from 1 to n, by chance; n is at most 32,767. (Not in Clipper.)

```ketch
? "You throw", RANDOM(6)
```

### RAT(part, text)

The place where a text is in another for the last time, or 0. `AT()` gives the first.

```ketch
? RAT("an", "banana"), AT("an", "banana")
```
```output
         4          2
```

### READVAR()

The name of the variable or field that is being filled in, in capitals; empty outside a `READ`, and for an element of an array. For a procedure of `SET KEY` or `VALID`.

See the example at [SET KEY](#set-key).

### RECNO()

The number of the current record.

One more than `LASTREC()` at the end of the table. `PACK` gives records other numbers: for a customer number, use a field.

### REPLICATE(text, n)

The text n times.

```ketch
? REPLICATE("-=", 5)
```
```output
-=-=-=-=-=
```

### RESTSCREEN(top, left, bottom, right, window)

Puts back what [SAVESCREEN()](#savescreentop-left-bottom-right) has kept. Use the same numbers.

### RIGHT(text, n)

The last n characters.

```ketch
? RIGHT("Ketch", 3)
```
```output
tch
```

### ROUND(number, decimals)

Rounded to so many decimals; a half goes up.

```ketch
? ROUND(2.345, 2)
? ROUND(19.99 * 0.21, 2)
```
```output
         2.35
         4.20
```

A negative number goes the other way: `ROUND(-2.5, 0)` is -3. With -1 to -9 written behind the comma it rounds to tens, hundreds and so on: `ROUND(1250, -2)` is 1300.

### ROW()

The line of the cursor, 0 to 24.

```ketch
@ 10, 5 SAY "Here"
r = ROW()
c = COL()
? r, c
```
```output
Here
        10          5
```

### SAVESCREEN(top, left, bottom, right)

Keeps a part of the screen, with its colours: for a window over what is there. It gives an array, for [RESTSCREEN()](#restscreentop-left-bottom-right-window). That is good until the procedure ends in which `SAVESCREEN()` stands; in a loop it is
the same one each time.

```ketch
@ 6, 10 SAY "What is behind the window"
DO Message WITH "Saved"
@ 20, 0 SAY "Ready"

PROCEDURE Message(text)
LOCAL behind := SAVESCREEN(5, 9, 9, 40)
@ 5, 9 CLEAR TO 9, 40
@ 5, 9 TO 9, 40
@ 7, 11 SAY text
WAIT ""
RESTSCREEN(5, 9, 9, 40, behind)
RETURN
```

A window of 34 by 7 takes half a second, and up to half a KB. A colour is that of two characters: begin at an even column and end at an odd one if the colours differ. Each line counts as one of the 207 variables, and there is one more.

### SCROLL(top, left, bottom, right, lines)

Moves what is in that part of the screen up by so many lines, or down if the number is below 0. The lines that come free are empty. With 0 all of it becomes empty: that is quick. The others take some tenths of a second.

### SECONDS()

A clock that counts seconds with two decimals: for measuring how long something takes.

```ketch
t = SECONDS()
FOR i = 1 TO 1000
NEXT
? "That took", SECONDS() - t
```

### SELECT()

The number of the selected work area.

See the example at [SELECT](#select).

### SETPRC(line, column)

Tells Ketch where the paper is: these are the new `PROW()` and `PCOL()`. Nothing is printed.

### SHAPE(picture [, line, text])

Makes a picture for [SPRITE()](#spriten--x-y--colour--picture--size). *picture* is 1 or 2. `SHAPE(1)` makes it empty: begin with that.

With a line, 1 to 21, and a text: each character is a point, 24 on a line. A blank or a `.` is an empty point, any other character a full one. A text of more than 24 characters goes on in the next lines, so ten lines fit in one text.

```ketch
SHAPE(1)
SHAPE(1, 1, "...##...")
SHAPE(1, 2, "..####..")
SHAPE(1, 3, "########")
SPRITE(1, 150, 90, 1)
```

There are no more than two pictures. For something that seems to walk, change between them.

### SOUND(frequency, ticks [, wave [, voice]])

A sound that fades out by itself, while the program goes on. *frequency* and *ticks* as for [TONE()](#tonefrequency-ticks): 440 is an A, 18 ticks are a second. The length is about right: the C64 knows only some lengths. At most 3,800 and 255; frequency 0 is silence.

*wave*: `"T"` soft (as without it), `"S"` sharp, `"P"` hollow, `"N"` noise, for a shot or the sea. *voice*: 1 to 3, for more sounds at the same time; without it 1. A new sound in a voice ends the old one.

```ketch
SOUND(440, 20)                          && a chord
SOUND(554, 20, "T", 2)
SOUND(659, 20, "T", 3)
? "The program goes on"
```

### SPACE(n)

n blanks: for the first value of a field in a form.

```ketch
? "[" + SPACE(3) + "]"
```
```output
[   ]
```

### SPRITE(n [, x, y [, colour [, picture [, size]]]])

Shows sprite n, 1 to 8, or moves it. `SPRITE(n)` alone switches it off, `SPRITE(0)` all of them. See [Sprites](#sprites).

- **x, y**: where its top left corner comes, in points: x 0 to 319, y 0 to 199. It can be partly outside of the screen: x from -23, y from -20. Further away it isn't seen. Decimals are left out, so `x = x + 0.5` gives a slow one.
- **colour**: 0 to 15, see [Graphics and sound](#graphics-and-sound). Without it the colour stays as it is.
- **picture**: 1 or 2, made with `SHAPE()`. Without it the one that it has, at first 1.
- **size**: 2 is twice as wide and high, 1 is normal. A sprite that was off gets size 1.

Where sprites overlap, the one with the lowest number is in front. A move takes 2 thousandths of a second; [MOVESPRITE()](#movespritex-y-dx-dy--first) is quicker for more of them.

```ketch
SHAPE(1)
SHAPE(1, 1, "########################")
SPRITE(1, 100, 50, 7)
SPRITE(2, 100, 80, 3, 1, 2)
```

### SQRT(number)

The square root, with 4 decimals; from 10,000 on with 2.

```ketch
? SQRT(16), SQRT(2)
```
```output
         4.0000          1.4142
```

0 for a negative number.

### STR(number [, width [, decimals]])

The number as a text, with blanks in front. With only a width it has no decimals. If you say nothing it is 10 wide, and the decimals that it has behind that, as `?` shows it. If the width is too small for all decimals you get fewer of them; if it is too small for the number itself, stars.

```ketch
? STR(12.345, 8, 2)
? STR(123.456, 5, 2)
? STR(12345, 3)
? LTRIM(STR(7)), LTRIM(STR(12.5)), LTRIM(STR(12.5, 8))
```
```output
   12.35
123.5
***
7 12.5 13
```

The width counts the point and the minus sign. The last decimal is rounded.

### STRTRAN(text, old [, new])

Puts the new text in the place of every old one. Without a new one the old ones are taken out.

```ketch
? STRTRAN("06-555-0123", "-", " ")
```
```output
06 555 0123
```

### STUFF(text, from, n, new)

Takes n characters out from this place on, and puts the new text there.

```ketch
? STUFF("Ketch", 1, 1, "Sk")
```
```output
Sketch
```

### SUBSTR(text, from [, n])

A part of the text, n characters from place `from`; without n to the end. A negative place counts from the end.

```ketch
? SUBSTR("Ketch", 2, 3)
? SUBSTR("Ketch", -2)
```
```output
etc
ch
```

### TONE(frequency, ticks)

A sound: how high, and how long. 18 ticks are a second. The program waits until it is over.

```ketch
TONE(440, 9)                            && half a second
```

### TRANSFORM(value, picture)

The value as a text in this form. See [Picture](#picture).

```ketch
? TRANSFORM(1234.5, "9,999.99")
? TRANSFORM("smith", "@!")
```
```output
1,234.50
SMITH
```

### TRIM(text)

Without the blanks at the end. `RTRIM()` is the same. Fields always have their full width, so you need it often.

```ketch
? TRIM("Smith   ") + "."
```
```output
Smith.
```

### TYPE(name)

The kind of the field or variable whose name is in the text: `C`, `N`, `D`, `L`, `A` for an array, or `U` if it isn't there. `"M->name"` is always the variable, `"a[1]"` an element. 

With a calculation or condition in a variable, `TYPE(f)`, you get the kind of its value, so you can see if `&f` is possible: it is tried once. `UE`: there is a mistake in it. `U`: a name in it isn't there. `UI`: a function
of the program is in it, and that isn't called, so the kind is unknown. (Between quotes, `TYPE("a + 1")`, the compiler wants a name. And only a program that uses such a macro somewhere, `? &f` or `SET FILTER TO &f`, has the translator; in others a calculation gives `U`.)

```ketch
USE customer
? TYPE("nothing")
f = "balance >"
? TYPE(f)
f = "balance > 100"
? TYPE(f), &f
```
```output
U
UE
L .T.
```

### UPDATED()

`.T.` if something was typed in the last `READ`. Handy to ask "Save the changes?" only when there are any.

See the example at [READ](#read).

### UPPER(text)

In capitals. Letters with an accent stay as they are.

```ketch
? UPPER("Ketch")
```
```output
KETCH
```

### VAL(text)

The number at the beginning of a text; 0 if there is none.

```ketch
? VAL("12.50 each")
```
```output
        12.50
```

Blanks in front don't matter; a comma is not a part of a number.

### VALTYPE(value)

What kind of value this is: `C`, `N`, `D`, `L`, `A` for an array, `U` for nothing. `TYPE()` wants the name of a variable, this the value itself. (From Clipper 5.)

```ketch
? VALTYPE("Smith"), VALTYPE(12.5)
```
```output
C N
```

### WAITSCREEN()

For games: waits until the C64 has nearly finished drawing its picture. (Not in Clipper.)

The C64 draws the screen 50 times a second, from the top down. (An American one 60 times.) Put `WAITSCREEN()` in the loop, just before what moves:

- Every picture then shows one step, not two or none. That is what makes a movement **smooth**.
- Nothing moves while it is drawn, so a sprite isn't torn in two.
- The game goes at the same speed on every C64 of the same kind.

What the loop does must be ready within one picture: 20 thousandths of a second. If it takes a little longer, `WAITSCREEN()` waits for the next picture, and the game does 25 steps a second. If it takes less than 2, there can be two steps in one picture.

```ketch
LOCAL x := 0
SHAPE(1)
SHAPE(1, 1, "########################")
SPRITE(1, 0, 100, 7)
DO WHILE x < 296
   x = x + 2
   WAITSCREEN()
   SPRITE(1, x, 100)
ENDDO
SPRITE(0)
```

It isn't a real function: the compiler puts a small loop in your program. So nothing is loaded for it. `samples/bounce.prg` is an example with five sprites.

### YEAR(date)

The year, with four digits.

```ketch
? YEAR(CTOD("25/12/2026"))
```
```output
      2026
```

---

# Operators

| | | |
|---|---|---|
| `+ - * /` | numbers | `7 / 2` is 3.50 |
| `%` | what is left after dividing | `17 % 5` is 2 |
| `+` | joins texts | `"C" + "64"` |
| `+ -` | dates and days | `today + 30`, `due - today` |
| `= <>` | the same, not the same (`#` and `!=` are `<>` too) | |
| `==` | texts: exactly the same, whatever `SET EXACT` says | |
| `< <= > >=` | numbers, dates, texts | |
| `$` | is the left text in the right one? | `"etc" $ "Ketch"` is .T. |
| `.NOT. .AND. .OR.` | conditions (`!` is `.NOT.`) | |

What comes first: `( )`, then the minus of a number, `* / %`, `+ -`, comparing, `.NOT.`, `.AND.`, `.OR.` The right side of `.AND.` and `.OR.` is only calculated if it matters.

`&name` is a macro: the text in the variable is the name of the field or variable that is meant.
`alias->field` is a field of another table, `M->name` always the variable.

---

# Picture

For `@ ... SAY`, `GET` and `TRANSFORM()`: `"@functions template"`, or one of the two.

| Functions | |
|---|---|
| `!` | capitals |
| `A` | only letters |
| `K` | the first character typed replaces the whole field |
| `R` | the fixed characters of the template are only shown, and not in the value |
| `S20` | show 20 characters of a longer text, and scroll |
| `Z` `B` `(` `X` | numbers: 0 as blanks; to the left; negative in ( ); DB behind a negative one |

| Template | |
|---|---|
| `X` | any character |
| `A` | a letter |
| `N` | a letter or digit |
| `9` | a digit, or a place of a number |
| `#` | a digit, blank or sign |
| `!` | a capital |
| `L` `Y` | yes or no: T F Y N; only Y N |
| `,` `.` | in a number: the thousands and the decimal point |
| `$` `*` | in a number: shown instead of the blanks in front |
| others | stand for themselves |

A number needs all its places in the template: `"9,999.99"` goes up to 9,999.99, and shows stars above that.

```ketch
? TRANSFORM(1234.5, "$$$,$$9.99")
? TRANSFORM(-12, "@( 9,999.99")
? TRANSFORM("0211234567", "@R (999) 999-9999")
? "[" + TRANSFORM(0, "@Z 999.99") + "]"
```
```output
$$1,234.50
  (12.00)
(021) 123-4567
[      ]
```

---

# Graphics and sound

The screen is a picture of **320 by 200 points**. Point 0, 0 is at the top left. A character is 4 points wide and 8 high: that gives the 80 columns and 25 lines. So the character at line 5, column 10 begins at point 40, 40.

| | |
|---|---|
| lines and points | [LINE()](#linex1-y1-x2-y2--how), [PLOT()](#plotx-y--how) |
| boxes | [@ ... TO](#--to) |
| blocks, shades, bars | the characters below, with `SAY` and [REPLICATE()](#replicatetext-n) |
| colours | [SET COLOR](#set-color), and `@ ... CLEAR TO` for a coloured block |
| sprites: pictures that move over the screen | [SHAPE()](#shapepicture--line-text), [SPRITE()](#spriten--x-y--colour--picture--size), [MOVESPRITE()](#movespritex-y-dx-dy--first) for more of them at once, [HIT()](#hita-b) |
| wait for the screen, for smooth movement | [WAITSCREEN()](#waitscreen) |
| letters that move smoothly | [GLIDE()](#glideletters-columns-lines-step-bottom) |
| joystick, keys that are held | [JOY()](#joyport-what) |
| sound | [SOUND()](#soundfrequency-ticks--wave--voice) goes on by itself, [TONE()](#tonefrequency-ticks) waits until it is over |
| chance, time | [RANDOM()](#randomn), [SECONDS()](#seconds) |

The functions `LINE`, `PLOT`, `SHAPE`, `SPRITE`, `MOVESPRITE`, `HIT`, `GLIDE`, `JOY` and `SOUND` are in a part of Ketch of their own, `KETCH.GAME`. The compiler only puts it on the disk of a program that uses one of them, and it is loaded at the first one.
On a stock 1541 that takes 8 seconds: do it before the game begins, for example with `SPRITE(0)`. None of them are in Clipper.

## Characters to draw with

| | |
|---|---|
| blocks | `█` 219   `▄` 220   `▌` 221   `▐` 222   `▀` 223 |
| shades | `░` 176   `▒` 177   `▓` 178 |
| single lines | `─` 196   `│` 179   `┌` 218   `┐` 191   `└` 192   `┘` 217   `├` 195   `┤` 180   `┬` 194   `┴` 193   `┼` 197 |
| double lines | `═` 205   `║` 186   `╔` 201   `╗` 187   `╚` 200   `╝` 188   `╠` 204   `╣` 185   `╦` 203   `╩` 202   `╬` 206 |

Type them in the source as they are, or use `CHR()` with the number. A chart takes one line for each bar:

```ketch
LOCAL sales[3], i, most := 1
sales[1] = 120
sales[2] = 300
sales[3] = 210
FOR i = 1 TO 3
   most = MAX(most, sales[i])
NEXT
FOR i = 1 TO 3
   ? STR(i, 2), REPLICATE("█", INT(sales[i] * 20 / most)), LTRIM(STR(sales[i]))
NEXT
```
```output
 1 ████████ 120
 2 ████████████████████ 300
 3 ██████████████ 210
```

`▄` and `▀` are half a line high: with them a drawing has 50 lines instead of 25.

A chart with lines:

```ketch
LOCAL v[6], i
v[1] = 30
v[2] = 55
v[3] = 42
v[4] = 80
v[5] = 95
v[6] = 70
CLEAR
LINE(40, 20, 40, 140)                   && the axes
LINE(40, 140, 260, 140)
SET COLOR TO GR+/B
FOR i = 2 TO 6
   LINE(i * 40 - 40, 140 - v[i - 1], i * 40, 140 - v[i])
NEXT
SET COLOR TO
FOR i = 1 TO 6
   @ 18, i * 10 SAY SUBSTR("JanFebMarAprMayJun", i * 3 - 2, 3)
NEXT
```

## Sprites

A sprite is a picture of 24 by 21 points that the C64 shows over the screen. It can be moved without drawing anything again, and what is behind it stays. There are 8 of them, but in Ketch only **two different pictures** at a time: more sprites can show the same one, each in its own colour.

A ball that bounces until a key is pressed:

```ketch
LOCAL x := 100, y := 80, dx := 2, dy := 1
CLEAR
@ 12, 30 SAY "Press a key to stop"
SHAPE(1)                                && picture 1, first empty
SHAPE(1, 1, "     ######")
SHAPE(1, 2, "   ##########")
SHAPE(1, 3, "  ############")
SHAPE(1, 4, " ####  ########")
SHAPE(1, 5, " ###  #########")
SHAPE(1, 6, "################")
SHAPE(1, 7, "################")
SHAPE(1, 8, "################")
SHAPE(1, 9, " ##############")
SHAPE(1, 10, " ##############")
SHAPE(1, 11, "  ############")
SHAPE(1, 12, "   ##########")
SHAPE(1, 13, "     ######")
SPRITE(1, x, y, 7)                      && sprite 1 in yellow
DO WHILE INKEY() = 0
   x = x + dx
   y = y + dy
   IF x < 1 .OR. x > 303
      dx = -dx
   ENDIF
   IF y < 1 .OR. y > 186
      dy = -dy
   ENDIF
   SPRITE(1, x, y)
ENDDO
SPRITE(0)                               && no sprites any more
```

- **Loading switches the sprites off.** They take time from the processor, and then the C64 can misread the drive. So Ketch switches them off when it uses the disk or the printer: for a table, a procedure from another file, or a part of Ketch. `SPRITE()` with
  their places shows them again. The best is a loop that needs nothing from the disk.
- The pictures are in the memory where a line for the printer is made. After printing, and after `RUN`, make them again.
- With `POKE()` you can use what else the C64 has: `POKE(53276, bits)` for sprites of more colours, `POKE(53275, bits)` to let them go behind the characters. The bits are 1 for sprite 1, 2 for sprite 2, then 4, 8, 16, 32, 64, 128.

## A small game

Catch what falls, with a joystick in port 2 or the keys A and D. It ends when you miss three. (It is `samples/catch.prg`: `./build.sh run catch`.)

```ketch
LOCAL x := 150, fx := 50, fy := 0, points := 0, missed := 0
CLEAR
SHAPE(1)
SHAPE(1, 1, "##                    ##")
SHAPE(1, 2, " ##                  ##")
SHAPE(1, 3, "  ####################")
SHAPE(1, 4, "   ##################")
SHAPE(2)
SHAPE(2, 1, "   ##")
SHAPE(2, 2, "  ####")
SHAPE(2, 3, " ######")
SHAPE(2, 4, "  ####")
SHAPE(2, 5, "   ##")
LINE(0, 199, 319, 199)
SPRITE(1, x, 180, 3, 1)                 && the plate
SPRITE(2, fx, fy, 7, 2)                 && what falls
DO WHILE missed < 3
   x = x + (JOY(2, "X") + JOY(0, "X")) * 5
   x = MIN(MAX(x, 0), 296)
   SPRITE(1, x, 180)
   fy = fy + 2 + points / 10            && faster and faster
   SPRITE(2, fx, fy)
   IF HIT(1, 2)
      points = points + 1
      SOUND(880, 4)
      fy = 0
   ELSEIF fy > 195
      missed = missed + 1
      SOUND(110, 9, "S")
      fy = 0
   ENDIF
   IF fy = 0
      fx = RANDOM(300)
      @ 0, 0 SAY points
   ENDIF
ENDDO
SPRITE(0)
CLEAR TYPEAHEAD
@ 12, 30 SAY "You have " + LTRIM(STR(points)) + " points"
```

Complete games to look at: `samples/letters` (letters, sprites, joystick, two players), `samples/cargo` (a maze with up to six sprites that move all the time, and how to keep that quick), `samples/trader` (a map, a ship of two sprites, sounds) and `samples/guess.prg`. [CARGO.md](CARGO.md) builds a game step by step.

**The colours of the C64**, for `SPRITE()`: 0 black, 1 white, 2 red, 3 cyan, 4 purple, 5 green, 6 blue, 7 yellow, 8 orange, 9 brown, 10 light red, 11 dark grey, 12 grey, 13 light green, 14 light blue, 15 light grey.

---

# Keys

In a form (`READ`):

| Key | |
|---|---|
| RETURN, cursor down | the next field; after the last one the form ends |
| cursor up | the field before |
| cursor left, right | in the field |
| SHIFT + RETURN | ready, from any field |
| RUN/STOP | leave the form, without the change in this field |
| INST/DEL | take out the character to the left |
| SHIFT + INST/DEL | make room |
| CLR/HOME, SHIFT + CLR/HOME | to the beginning; clear the field |

The numbers that `INKEY()` and `LASTKEY()` give, as in Clipper:

| | | | |
|---|---|---|---|
| RETURN | 13 | cursor up | 5 |
| RUN/STOP | 27 | cursor down | 24 |
| SHIFT + RETURN | 23 | cursor left | 19 |
| INST/DEL | 8 | cursor right | 4 |
| CLR/HOME | 1 | F1 | 28 |
| SHIFT + CLR/HOME | 6 | F2, F3 ... F8 | 255, 254 ... 249 |
| SHIFT + INST/DEL | 22 | | |

Letters and digits give their code: `CHR(INKEY(0))` is the character. For `SET KEY`, F2 can also be written as -1, F3 as -2 and so on, as in Clipper.

---

# Limits

| | |
|---|---|
| Numbers | up to 2,147,483,647, or 21,474,836.47 with two decimals; at most 6 decimals |
| Texts | 255 characters |
| Dates | adding at most 32,767 days at a time |
| Variables and array elements | 207 at a time; 248 names in the whole program |
| Names | 10 characters count |
| Procedures and functions | 254 |
| Calls inside each other | 32 |
| Files of a program | 100, together 64 KB of p-code (some 4,000 lines) |
| Tables open | 6, each with one index. Memory is the limit before that: with an index each, three small ones, or two of more than 200 records and a small one |
| A table | 65,000 records, 32 fields, 512 characters a record; numbers at most 10 wide |
| A form | 24 `GET`s; a menu 16 `PROMPT`s |
| A page | 66 lines, 160 columns (most printers have 80) |

Memory is often the first limit: see "Bigger programs" in `MANUAL.md`.

---

# Messages

**The compiler** stops at the first mistake, with the file and the line. **On the C64** the program ends with `Error in line 12: ...`, or `Error in INVOICE, line 3: ...` for a part from another file. Changes in tables are saved first.
A program can catch errors itself with [BEGIN SEQUENCE](#begin-sequence); `ERROR()` gives the number, `MESSAGE()` the text.

| | Message | What it means, and what to do |
|---|---|---|
| 1 | wrong type | a text where a number is needed, or the other way round. Use `STR()` or `VAL()`. Also: a variable without a value |
| 2 | no such variable | a typing error, or a field while its table isn't the selected one. In a line with a [macro](#macros): what is in the text can't be calculated |
| 3 | number too big | over the limit, or it doesn't fit in the field |
| 4 | division by zero | |
| 5 | text longer than 255 | |
| 6 | out of memory | too many tables or too much code at the same time. Close a table, or put procedures in files of their own |
| 7 | too many variables | more than 207 at a time, the elements of arrays included |
| 8 | too many calls | more than 32 inside each other, or too many `LOCAL`s in them: often a procedure that calls itself for ever |
| 9 | wrong arguments | |
| 10 | bad p-code | the files on the disk don't belong together |
| 11 | what the drive said | for example `62,FILE NOT FOUND`, `63,FILE EXISTS`, `72,DISK FULL`, `26,WRITE PROTECT ON`; or "is the disk full?" |
| 12 | bad file name | more than 16 characters with its ending, or empty |
| 13 | no table is open | `USE` is missing, or another work area is selected |
| 14 | not on the screen | a line over 24 or a column over 79 |
| 15 | too many GETs, PROMPTs or keys | 24, 16 and 24 |
| 16 | no such field | |
| 17 | not a key for an index | use `UPPER(textfield)`, a number field or a date field |
| 18 | no index is open | `SEEK` without `INDEX ON` or `SET INDEX TO` |
| 19 | A file of the program ... is missing or too old | a KETCH.* or .KP file isn't on the disk, or comes from another build |
| 20 | CONTINUE without LOCATE | |
| 21 | SELECT: at most 6 tables | |
| 22 | no table with this alias is open | |
| 23 | no printer | it is off, or not device 4: test with `ISPRINTER()` |
| 24 | no such element | the number of an array element is 0, or higher than the array is long |
| 25 | file is open | `ERASE`, `RENAME` or `COPY FILE` with a table or index that is in use: close it first |
| 26 | BREAK without BEGIN SEQUENCE | |

---

# How long things take

Thousandths of a second, measured in the simulator of the tests and not on a real C64. They help to choose between two ways; in a program that waits for the user nothing of this matters.

| | | | |
|---|---|---|---|
| `x = 1`, `x = x + 1` | 0.2 | `SUBSTR()`, `LEFT()`, `UPPER()` | 2 |
| `x + y`, `x - y` | 0.6 | `s + t` | 1.6 |
| `x * y` | 2 to 3 | `STR()` | 4 to 5 |
| `x / y` | 4 to 9 | `TRANSFORM()` | 6.5 |
| `x % y` | 2 | `INT()`, `ROUND()` | 3 |
| `IF x < 3` | 0.5 | calling a procedure | 1 |
| `a[i]` | 0.7 | `@ ... SAY`, 5 or 40 characters | 3, 9 |
| `LEN()`, `EOF()`, `PEEK()` | 0.5 | `@ ... SAY` of a number, with a picture | 6, 10 |
| most other functions | 1 to 2 | `CLEAR` | 50 |
| `SPRITE()`, `HIT()`, `JOY()`, `PLOT()` | 2 | `LINE()` over the whole screen | 70 |
| `MOVESPRITE()` of 1, 4 or 8 sprites | 1.7, 3, 4.5 | `LINE()` of 8 points | 4 |
| `SKIP` in a table in memory | 2 | `?` at the bottom: the screen scrolls | 95 |
| using a number field | 2 | reading 1,000 characters on a 1541, on a fast drive | 2,500, 200 |

**To make a program quicker**
- Calculate outside the loop what stays the same in it. `x * 0.25` is quicker than `x / 4`.
- Several totals in one `SUM` are quicker than one after another.
- Print a page with `@ ... SAY`, and ask before the next one: that avoids the scrolling of `?`.
- `SEEK` instead of `LOCATE` in a big table; `SET ORDER TO 0` for a loop over all of it; `WHILE` after a `SEEK` instead of `FOR`:
  `SEEK "SM"` and then `COUNT TO n WHILE UPPER(name) = "SM"`.
- **On a stock 1541 loading is what takes the time**: 400 characters a second. Every part of Ketch (KETCH.*) that must be loaded takes 8 seconds. So open tables first and the indexes after that, keep a table open that you need again soon,
  and do changes in several tables before one `COMMIT`. `FILE()` needs a part too: `BEGIN SEQUENCE` around `USE` is quicker to see if a table is there.
- A fast drive, or a cartridge or KERNAL with fast loading, helps more than anything else.

---

# The compiler

Ketch is translated on a PC or Mac, with Python 3:

    python3 compiler/ketch.py my.prg                     makes build/my.c64.prg, and the files that belong to it
    python3 compiler/ketch.py my.prg -d customer.dbf     ... and a disk build/my.d64 with everything, and this table
    python3 compiler/ketch.py my.prg -r customer.dbf     ... and starts it in VICE
    python3 compiler/ketch.py menu.prg -d game.prg       two programs on one disk, for RUN

| Option | |
|---|---|
| `-o NAME` | another name for the program file |
| `-d` | make a disk |
| `-r` | make a disk, and start VICE |
| `-w` | warn when a procedure changes a variable that it has not declared: often a forgotten `LOCAL` |
| `-u` | don't pack the program. A packed one is a quarter smaller and loads 25 seconds quicker on a stock 1541, but needs 4 seconds to unpack itself: with a very fast drive `-u` starts sooner |
| `-p`, `-l` | write only the p-code; list it (for who wants to know how it works: `PCODE.md`) |

It tells how much memory is free. With less than some 3,000 bytes for a program with tables, put big procedures in files of their own.

---

# If you know Clipper

Ketch follows Summer '87. From Clipper 5 it has `LOCAL`, `STATIC`, `:=`, parameters between brackets, `RECOVER` and `VALTYPE()`. [CLIPPER.md](CLIPPER.md) tells how to bring a Clipper program to the C64. What is different or missing, and what to do instead:

| Clipper | In Ketch |
|---|---|
| `.NTX`, more than one index, a key of several fields | one `.64X` index for each table, on one field: `UPPER(text)`, a number or a date. For two fields together make an extra field with both in it |
| memo fields | not there. Use a second table with a record for each line of text |
| `LIST`, `DISPLAY` | a loop with `?`, or `DBEDIT()` |
| `INPUT`, `CANCEL`, `RELEASE` | `GET` or `VAL()` after `ACCEPT`; `QUIT`; not needed |
| `FIND` | `SEEK` |
| `SORT`, `TOTAL`, `JOIN`, `UPDATE ON` | an index with `COPY TO`; a loop with `SUM ... WHILE`; `SET RELATION` |
| `REPORT FORM`, `LABEL FORM` | write the list yourself: see `samples/orders.prg` and `samples/shop/money.prg` |
| `COPY TO` and `APPEND FROM` with `SDF`, `DELIMITED` | they are there. The character behind `WITH` must stand between quotes, and is written twice when it is in a text |
| `SAVE SCREEN` with a table open | takes up to 2.5 KB: use `SAVESCREEN()` for the window only |
| `SAVE TO`, `RESTORE FROM` (variables) | a table with one record |
| `FOPEN()`, `FREAD()` and the like, `MEMOEDIT()` | not there |
| networks: `RLOCK()`, `USE ... EXCLUSIVE` | not there |
| `RUN` a DOS command | `RUN` starts another Ketch program, and doesn't come back |
| `&condition` | works in values, `FOR`, `WHILE` and `SET FILTER TO &f`, up to some 140 characters. Whole statements don't, and `alias->&f` neither: see [Macros](#macros) |
| `FILE("name")` without an ending | looks for NAME.DBF; Clipper for a file without an ending |
| dates MM/DD/YY at the start | DD/MM/YYYY: use `SET DATE AMERICAN`. The year always has four digits |
| `a - b` for texts, `**` | `TRIM(a) + b`; multiply in a loop |
| `SET EPOCH`, `DECIMALS`, `MARGIN`, `FORMAT`, `FUNCTION`, `ALTERNATE TO`, `CONFIRM OFF`, `ESCAPE OFF` | not there. A full field waits for RETURN. [SET CONFIRM and others](#set-confirm-and-others) tells which settings can stay in a program |
| `CREATE`, `COPY` over a file that exists | stops with "FILE EXISTS": use `ERASE` first |
| `DATE()` | is empty until the program sets it: a C64 has no calendar |
| floating point | exact decimals, at most 10 digits |
| PgUp, PgDn, Esc, Home, End | `-`, `+`, RUN/STOP, CLR/HOME, SHIFT + CLR/HOME |

New in Ketch, and not in Clipper: `CREATE TABLE` with a list of fields, `@ ... INVERT`, `RANDOM()`, `PEEK()`, `POKE()`, `LINE()`, `PLOT()`, `SPRITE()`, `MOVESPRITE()`, `WAITSCREEN()`, `SHAPE()`, `HIT()`, `GLIDE()`, `JOY()`, `SOUND()`, `FIELDSIZE()`, `FIELDDECI()`, and `DATE(day)` to set the date.

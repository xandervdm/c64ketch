# C64 Ketch: reference

Every statement and every function, in alphabetical order. `MANUAL.md` explains the language from the beginning; this is to look things up.

**How to read it.** Words in capitals are typed as they are (small letters work too). `[ ]` can be left out, `|` means one of
these, `...` more of the same. *condition* is anything that is `.T.` or `.F.`. The examples have been compiled and run by the tests; they use the
tables `customer.dbf` (40 customers) and `orders.dbf` from `samples`.

**Contents:** [Statements](#statements) · [Scope: which records](#scope) · [Functions](#functions) · [Operators](#operators) ·
[Picture](#picture) · [Keys](#keys) · [Limits](#limits)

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

### @ ... TO

    @ line, column TO line, column [DOUBLE | INVERT]

Draws a box, from the top left corner to the bottom right one. `DOUBLE`: with double lines. `INVERT` draws nothing, but turns the characters of the first line round, blue on white; a second
time turns them back. (That is not in Clipper.)

### @ ... CLEAR

    @ line, column CLEAR [TO line, column]

Makes a part of the screen empty; without `TO` everything to the bottom right.

### @ ... PROMPT

    @ line, column PROMPT text

A choice of a menu; see [MENU TO](#menu-to). At most 16.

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

### AVERAGE

    AVERAGE value [, value ...] TO name [, name ...] [scope]

The average over all records, or those of the [scope](#scope). See [SUM](#sum).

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

Does the statements of the first case that is true, and no other. `OTHERWISE`: if none is.

### DO WHILE

    DO WHILE condition
       statements
       [LOOP]
       [EXIT]
    ENDDO

Repeats as long as the condition is true. It is looked at before each round. `LOOP` goes on with the next round, `EXIT` leaves the loop.

### EJECT

Goes to the next page on the printer, and to line 0. On a printer that is done with empty lines (a page has 66), in a file with a form feed.

### ERASE

    ERASE file
    DELETE FILE file

Deletes a file. The name must be complete: `ERASE old.dbf`. Nothing happens if there is no such file. It can't be a table or an index that is open.

### EXIT

Leaves the `DO WHILE` or `FOR` around it.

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

### GO

    GO n
    GO TOP
    GO BOTTOM

To record number n, the first one or the last one. With an index, `TOP` and `BOTTOM` are those of the index. `GO n` also goes to a record that a filter hides. `GOTO` is the same.

### IF

    IF condition
       statements
    [ELSEIF condition
       statements ...]
    [ELSE
       statements]
    ENDIF

### INDEX ON

    INDEX ON UPPER(textfield) TO name
    INDEX ON numberfield TO name
    INDEX ON datefield TO name

Makes an index, a file NAME.64X with the order of a field, and opens it. The table is then in that order, and `SEEK` can find values. A text field needs `UPPER()`: the order is that of the
capitals. The first 10 characters decide. One index at a time for each table. The field can be a macro: `INDEX ON &f TO name`.

It reads the whole table. The next time, `SET INDEX TO name` is quicker.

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

### PARAMETERS

    PARAMETERS name [, name ...]

The names for what the caller gives, as Summer '87 has it: these are private and not local. Shorter: put them behind the name of the procedure.

### PRIVATE

    PRIVATE name [:= value] [, name[n] ...]

Makes variables for this procedure and those it calls. One with the same name that the caller has is hidden meanwhile. A variable that isn't declared at all is private too.

### PROCEDURE

    PROCEDURE name[(name, name ...)]
       statements
    RETURN

Begins a procedure; call it with `DO name`. The names between brackets are the parameters, and `LOCAL`.

### PUBLIC

    PUBLIC name [:= value] [, name[n] ...]

Makes variables for the whole program, until it ends. The first value is `.F.`

### QUIT

Ends the program. All tables are saved and closed.

### READ

Lets the user fill in the fields that `GET` has put on the screen. Afterwards `LASTKEY()` tells how the user left it: 27 is RUN/STOP. See [Keys](#keys).

### RECALL

    RECALL [scope]

Takes the mark of `DELETE` off.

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

### RETURN

    RETURN [value]

Back to the caller; from a function with a value. At the end of a procedure it can be left out. In the main program it ends the program.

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

Chooses the work area that everything after it works with: 1 to 6, or the name of the table that is open there. `SELECT 0`: one that is free. Each area has its own table,
index, filter and current record.

### SET COLOR

    SET COLOR TO [text/background [, text/background of a GET [, border]]]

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

`SET COLOR TO W+/B, N/W, B`: white on blue, fields black on light grey, a blue border. Without a border in it, `SET COLOR` leaves the border as it is. The letters must be in the program itself, not in a variable. `CLEAR` gives the whole screen
these colours, and `@ ... CLEAR TO` a part of it.

The C64 has one pair of colours for two characters: an even column and the one behind it. So begin a text with another colour at an even column.

```ketch
SET COLOR TO W+/B
CLEAR
SET COLOR TO R+/B
@ 10, 10 SAY "Not paid yet"
SET COLOR TO
```

### SET CONSOLE

    SET CONSOLE ON | OFF

`OFF`: `?` doesn't show anything on the screen, for example while it prints.

### SET CURSOR

    SET CURSOR ON | OFF

`OFF`: no cursor is shown in a form.

### SET DATE

    SET DATE BRITISH | FRENCH | AMERICAN | ANSI

How dates are shown and typed: DD/MM/YYYY (the first two, and at the start), MM/DD/YYYY, or YYYY-MM-DD.

### SET DELETED

    SET DELETED ON | OFF

`ON`: records that are marked as deleted are passed over. At the start it is `OFF`.

### SET DEVICE

    SET DEVICE TO PRINT | SCREEN

Where `@ ... SAY` goes. On paper, line 0 to 65 and column 0 to 79 are a page; a line above the last one begins a new page. `GET` does nothing meanwhile.

### SET EXACT

    SET EXACT ON | OFF

How `=` compares texts. `OFF`, at the start: `"Smith" = "Sm"` is true, because only as many characters are compared as the right side has. `ON`: both must be the same, but
for blanks at the end.

### SET FILTER

    SET FILTER TO [condition]

From now on only the records are seen for which the condition is true. Without a condition: all of them again. The current record stays where it is until the next move,
so use `GO TOP`. It is calculated for every record: `SEEK` with an index is quicker. `LOCAL` variables can't be used in it.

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

### SET ORDER

    SET ORDER TO 0 | 1

0: the order of the file, 1: that of the index. The index stays open, and follows changes. A loop over a big table is much faster in the order of the file.

### SET PRINT

    SET PRINT ON | OFF

`ON`: what `?` and `??` show is printed as well.

### SET PRINTER

    SET PRINTER TO name
    SET PRINTER TO [LPT1 | LPT2]

With a name: what is printed goes to a text file on the disk, with `.PRN` behind its name if it has no ending. An old one is replaced. Without a name: the file is closed, and it is the printer
again, device 4 (`LPT1`) or 5 (`LPT2`).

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

### SKIP

    SKIP [n]

n records further, or back if n is negative; without a number 1. After the last one the table is at `EOF()`.

### STATIC

    STATIC name [:= value] [, name[n] ...]

Makes variables that only this procedure can see, but that keep their value between calls. The first value is given only once. (From Clipper 5.)

### STORE

    STORE value TO name [, name ...]

Gives several variables the same value.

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

### USE

    USE name [INDEX name] [ALIAS name]
    USE (expression)
    USE

Opens a table in the selected work area, at its first record; the one that was open there is closed. The alias is the name of the file, or another name for `name->field`. `USE` alone closes the
table. The name can come from a variable: `USE (file)` or `USE &file`.

### WAIT

    WAIT [text] [TO name]

Shows a text and waits for a key; without a text "Press any key to continue...". `LASTKEY()` is the number of the key. With `TO` its character goes to *name*.

---

### ZAP

Takes all records out of the table, for good. It doesn't ask. Much faster than `DELETE ALL` and `PACK`.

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
| a letter | the next one that begins with it |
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

### ADEL(array, n)

Takes element n out. The ones behind it move up; the last one has no value any more.

### ADIR(pattern [, array])

How many files on the disk have such a name. There can be one `*` in it: `*.DBF`, `CUST*`. With an array, the names go into it, as far as there is room; use `ASORT()` to
put them in order.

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
the source as they are: `@ 5, 10 SAY "░▒▓█ ▄▀ ┌─┐"`. A bigger coloured block is quicker with `SET COLOR` and `@ ... CLEAR TO`. The signs below 32, such as the hearts and arrows, are not there.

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
- **function**: the name of a function of your own, between quotes (`"Edit"`, or `""` for none). It is called with two values: what happened, and the number of the column.
  `ROW()` and `COL()` are then the place on the screen.

| What happened | | The function gives | |
|---|---|---|---|
| 0 | nothing: no key is waiting | 0 | leave |
| 1, 2 | the user tried to go past the first or the last record | 1 | go on |
| 3 | there are no records | 2 | show all of it again |
| 4 | another key: see `LASTKEY()` | | |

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

### DELETED()

Is the current record marked as deleted?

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

### ERROR()

The number of the last error that [BEGIN SEQUENCE](#begin-sequence) caught, or 0. 11 is an error of the drive.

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

### FOUND()

Did the last `SEEK`, `LOCATE` or `CONTINUE` in this work area find something?

### GLIDE(letters, columns, lines, step, bottom)

For games: moves a number of letters down, smoothly, all in one call. The first three are arrays of the same length. A letter is a small tile, two characters wide. (Not in Clipper.)

- **letters**: what is on the tiles, one character each.
- **columns**: where, 0 to 78, an even number.
- **lines**: how far down, in points: the screen has 200, and a line of text is 8 of them. Whole numbers. 0 means that there is no tile, and 1 is the top. `GLIDE()` adds *step* to all that are not 0.
- **step**: how many points further, at most 9. **bottom**: a tile that would come below this point disappears, and its number in *lines* becomes 0.

A tile has the colours that are there already, so give its column a colour first, with `SET COLOR` and `@ ... CLEAR TO`. To take a tile away, clear that part of the screen and make its line 0. Ten tiles take
some 12 thousandths of a second. The first call can load a part of Ketch from the disk: make that one before the game begins. `samples/letters` is an example.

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

### IIF(condition, a, b)

a if the condition is true, else b. Only that one is calculated. `IF()` is the same.

```ketch
? IIF(3 > 2, "yes", "no")
```
```output
yes
```

### INKEY([seconds])

The number of a key that is pressed, or 0. `INKEY(0)` waits for one, `INKEY(5)` at most 5 seconds. Only whole seconds: `INKEY(0.5)` is `INKEY(0)`. For a shorter time, use `INKEY()` in a loop with
`SECONDS()`. See [Keys](#keys).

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

### ISPRINTER()

Is there a printer? `.T.` too when it prints to a file.

### LASTKEY()

The number of the last key that was used. 27 is RUN/STOP, 13 RETURN.

### LASTREC()

The number of records in the table, deleted ones included. `RECCOUNT()` is the same.

### LEFT(text, n)

The first n characters.

```ketch
? LEFT("Ketch", 3)
```
```output
Ket
```

### LEN(text or array)

The number of characters, or of elements.

```ketch
? LEN("Ketch")
```
```output
         5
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

What is left after dividing; the same as `a % b`. The sign is that of a.

```ketch
? MOD(17, 5)
```
```output
         2
```

### MONTH(date)

The month, 1 to 12.

```ketch
? MONTH(CTOD("25/12/2026"))
```
```output
        12
```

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

### POKE(address, value)

Writes a byte in the memory of the C64. A wrong one can crash it. (Not in Clipper.)

### PROW()

The line on the printed page, from 0. `EJECT` sets it to 0.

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

### RECNO()

The number of the current record.

### REPLICATE(text, n)

The text n times.

```ketch
? REPLICATE("-=", 5)
```
```output
-=-=-=-=-=
```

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

### ROW()

The line of the cursor, 0 to 24.

### SECONDS()

A clock that counts seconds with two decimals: for measuring how long something takes.

### SELECT()

The number of the selected work area.

### SETPRC(line, column)

Tells Ketch where the paper is: these are the new `PROW()` and `PCOL()`. Nothing is printed.

### SPACE(n)

n blanks: for the first value of a field in a form.

```ketch
? "[" + SPACE(3) + "]"
```
```output
[   ]
```

### SQRT(number)

The square root, with 4 decimals; from 10,000 on with 2.

```ketch
? SQRT(16), SQRT(2)
```
```output
         4.0000          1.4142
```

### STR(number [, width [, decimals]])

The number as a text, with blanks in front: 10 wide and without decimals if you say nothing. If it doesn't fit you get stars.

```ketch
? STR(12.345, 8, 2)
? STR(12345, 3)
? LTRIM(STR(7))
```
```output
   12.35
***
7
```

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

The kind of the field or variable whose name is in the text: `C`, `N`, `D`, `L`, `A` for an array, or `U` if it isn't there.

```ketch
? TYPE("nothing")
```
```output
U
```

### UPDATED()

`.T.` if something was typed in the last `READ`. Handy to ask "Save the changes?" only when there are any.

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

### VALTYPE(value)

What kind of value this is: `C`, `N`, `D`, `L`, `A` for an array, `U` for nothing. `TYPE()` wants the name of a variable, this the value itself. (From Clipper 5.)

```ketch
? VALTYPE("Smith"), VALTYPE(12.5)
```
```output
C N
```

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

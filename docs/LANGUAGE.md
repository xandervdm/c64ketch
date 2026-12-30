# What works in C64 Ketch

The short list, for those who know Clipper. `TUTORIAL.md` is for beginners, `MANUAL.md` explains the language with examples, and
`REFERENCE.md` has the details of every statement and function. `CLIPPER.md` tells how to bring a Clipper program to the C64.

Anything not listed here doesn't work yet. The compiler says so, with the line.

**Statements:** `? ??`, `x = value` or `x := value`, `STORE ... TO`, `PRIVATE`, `PUBLIC`, `LOCAL`,
`STATIC` `DECLARE name[n]` (all four also with `:= value` or as an array `[n]`), `PARAMETERS`,
`IF ELSEIF ELSE ENDIF`, `DO CASE CASE OTHERWISE ENDCASE`, `DO WHILE ENDDO`, `FOR TO STEP NEXT`, `LOOP`,
`EXIT`, `END` for every block but `FOR`, `DO name WITH`, `PROCEDURE`, `FUNCTION`, `RETURN`, `QUIT`, `RUN name [WITH text]`, `SET PROCEDURE TO name`, `BEGIN SEQUENCE RECOVER END`, `BREAK`. Comments: `*`, `NOTE`, `&&`. `;` continues
a line. Four letters of a statement are enough; names count to 10 characters.

**Screen (80 columns):** `CLEAR`, `@ r, c SAY value [PICTURE p]`,
`@ r, c [SAY ...] GET name [PICTURE p] [RANGE low, high] [VALID condition]`, `READ`,
`@ r, c TO r, c [DOUBLE]`, `@ t, l, b, r BOX signs`, `@ r, c CLEAR [TO r, c]`, `@ r, c`, `CLEAR GETS`, `TEXT ... ENDTEXT`, `SET COLOR TO` (also `&name` and `(value)`),
`@ r, c PROMPT text [MESSAGE text]`, `SET MESSAGE TO`, `MENU TO`, `SAVE SCREEN [TO name]`, `RESTORE SCREEN [FROM name]`, `WAIT [text] [TO name]`, `ACCEPT [text] TO name`.

**Keys:** `SET KEY n TO [procedure]`, `KEYBOARD text`, `CLEAR TYPEAHEAD`, `SET CURSOR ON/OFF`.

**Tables (up to 6):** `USE name [ALIAS x]`, `USE (expression)`, `USE`, `SELECT n`, `SELECT alias`, `CLOSE DATABASES`, `GO n`, `GO TOP`, `GO BOTTOM`,
`SKIP`, `APPEND BLANK`, `COMMIT`, `PACK`, and with a scope:
`REPLACE [scope] field WITH value, ...`, `DELETE [scope]`, `RECALL [scope]`, `COUNT [scope] TO x`,
`SUM values [scope] TO names`, `AVERAGE values [scope] TO names`, `LOCATE [scope] FOR condition`, `CONTINUE`.
The scope is one or more of `ALL`, `REST`, `NEXT n`, `RECORD n`, `FOR condition`, `WHILE condition`.

**Files:** `CREATE TABLE name (field type(length, decimals), ...)` (not in Clipper), `CREATE name [FROM structure]`, `COPY STRUCTURE [EXTENDED] TO name`,
`COPY TO name [FIELDS names] [scope]`, `APPEND FROM name [scope]`, `ERASE file` or `DELETE FILE file`, `RENAME file TO file`, `COPY FILE file TO file`, `ZAP`.

**Relations:** `SET RELATION TO [value INTO alias, ...] [ADDITIVE]`.

**Printing:** `SET PRINT ON/OFF`, `SET CONSOLE ON/OFF`, `SET DEVICE TO PRINT/SCREEN`, `SET PRINTER TO [name]` (`.PRN`), `SET PRINTER TO LPT1/LPT2` (devices 4 and 5),
`EJECT`.

**Settings:** `SET DELETED`, `SET EXACT`, `SET SOFTSEEK` (`ON` or `OFF`), `SET FILTER TO [condition]`,
`SET DATE BRITISH`, `FRENCH`, `AMERICAN` or `ANSI`.
These are taken but do nothing: `SET SCOREBOARD`, `BELL`, `EXCLUSIVE`, `TYPEAHEAD`, `CONFIRM ON`, `ESCAPE ON`, `INTENSITY ON`, `CENTURY ON`, `WRAP ON`, `DELIMITERS OFF`, `UNIQUE OFF`, `FIXED OFF`, `ALTERNATE OFF`.

**Indexes (one for each table):** `INDEX ON UPPER(textfield) TO name`, `INDEX ON numberfield TO name`,
`INDEX ON datefield TO name` (or `DTOS(datefield)`), `USE table INDEX name`, `SET INDEX TO [name]`, `CLOSE INDEX`,
`SET ORDER TO 0` or `1`, `SEEK value`, `REINDEX`.

**Macros:** `&name`, where the text is the name of a field or variable: in values, `REPLACE`, `STORE`, `INDEX ON`, `GET`, `SET FILTER`, `SET COLOR` and before `=`. `&name.2` is a name of parts, `&name[i]` an element. In values and in `SET FILTER TO &name` a whole expression can be in it, and `&(value)` is possible: translated on the C64, some 140 characters at most. `EXTERNAL name` for functions that are only used there.
In a text (`"&name..dbf"`) and in a file name (`USE cust&year`) it is replaced by what is in the variable. `INDEX ON &key` also takes `UPPER(field)` and `DTOS(field)` in the text.

**Operators:** `+ - * / %`, `= == <> # != < <= > >= $`, `.AND. .OR. .NOT. !`, `( )`.

**Functions:** `ABS ACHOICE ACOPY ADEL ADIR AFIELDS AFILL AINS ALIAS ALLTRIM ASC ASCAN ASORT AT BOF CDOW CHR CMONTH COL CTOD DATE DAY DBEDIT DELETED DOW DTOC DTOS EMPTY
EOF ERROR FCOUNT FIELD FIELDDECI FIELDNAME FIELDSIZE FILE FOUND GLIDE HIT IF IIF INDEXEXT INDEXKEY INKEY INT ISCOLOR ISPRINTER JOY LASTKEY LASTREC LEFT LEN LINE LOWER LTRIM MAX MESSAGE MIN MOD MONTH MOVESPRITE NEXTKEY PCOL PCOUNT
PEEK PLOT POKE PROW RANDOM RAT READVAR RECCOUNT RECNO REPLICATE RESTSCREEN RIGHT ROUND ROW RTRIM SAVESCREEN SCROLL SECONDS SELECT SETPRC SHAPE SOUND SPACE SPRITE SQRT STR STRTRAN STUFF SUBSTR TONE TRANSFORM TRIM TYPE
UPDATED UPPER VAL VALTYPE WAITSCREEN YEAR`.

**Dates:** `date + n`, `n + date`, `date - n` (at most 32,767 days), `date - date` (days). An empty date stays empty, and counts as 0 days.

## More than one table

- Each table has its own work area, 1 to 6 (or A to F). `SELECT 2` goes to area 2, `SELECT 0` to one that is free, `SELECT customer`
  to the one where customer is open. `USE` opens a table in the selected area, and closes the one that was there.
- `customer->name` is a field of another table, as quick as one of its own: no SELECT is needed. `M->name` is always the variable.
  `REPLACE customer->name WITH ...` works too. A GET is only possible on a field of the selected table.
- The alias is the name of the file, or what follows ALIAS. After `USE (expression)` there is only one with ALIAS.
- Record, index, filter, LOCATE, EOF() and FOUND() belong to each table. SET DELETED, EXACT and SOFTSEEK are for all.
- `COMMIT` saves all tables, `CLOSE DATABASES` and the end of the program save and close all.
- A LOCATE whose condition uses LOCALs ends at a SELECT.
- Don't open the same table twice.
- **Memory is the limit.** Each table takes 1 to 2 KB besides its index (12 bytes for a record), or all of it for a small one that
  fits. The free memory is told by `ketch.py`. Put big procedures in files of their own.
  In practice: three tables at the same time, or two with more than 200 records and a small one, each with its index. When memory gets short, a table uses less, and an index of
  70 to 200 records moves to the disk.
- `SET RELATION TO value INTO alias, ... [ADDITIVE]`: the other table moves when it is used, not before. A table can follow only one other.
- **Look up in the small table.** One that is in memory as a whole answers at once. In a table that stays on the disk, SEEK takes a 1541 about
  2 to 5 seconds, the first time a bit more; with 1,000 records or more it is wise to show that something is going on.

## More than one source file

- `DO invoice` without a `PROCEDURE invoice` in the program uses the file `invoice.prg` next to it. That becomes a file
  INVOICE.KP on the disk of the C64, which is **loaded when it is called**. The same goes for a function: `Vat(x)` and `vat.prg`.
- The file can begin with `PROCEDURE invoice` or `FUNCTION invoice(...)`, or at once with its statements (and
  `PARAMETERS`). It can have more procedures; everybody can call them.
- Loaded code stays in memory as long as there is room, so a second call is quick. When the room is needed, code that
  isn't running goes first; then a small table goes back to the disk. All of this happens by itself.
- `SET PROCEDURE TO tools`, in the main program, adds the procedures of `tools.prg` to the part that is always in memory: for
  small functions that are used everywhere.
- Good files are big and seldom used, such as a form or a report. A loop that calls a file which doesn't fit beside
  its caller loads code all the time. Up to 100 files; the p-code of all together can be 64 KB, some 4,000 lines.
- An error tells the file and its line: `Error in INVOICE, line 12: ...`. The line numbers are in a file too, `MY.KL` for `my.prg`. Without it on the disk
  the message has a "place" instead of a line.
- All files belong together: after compiling, copy all of them to the disk (`ketch.py my.prg -d` makes a disk with everything).

## LOCAL and STATIC, from Clipper 5

- A `LOCAL` variable can only be seen in its own procedure; those it calls can't change it by accident. Each call has new
  ones. A `STATIC` one is as private, but keeps its value until the program ends; the value behind `:=` is
  only given the first time.
- `FUNCTION Total(a, b)` and `PROCEDURE Show(text)` make their parameters LOCAL. `PARAMETERS a, b` makes them
  PRIVATE, as in Summer '87. Both work, but not together in one procedure.
- Declare them before their first use. They come before a field with the same name.
- They can be used in GET, VALID, MENU TO and in every condition except SET FILTER, which works on after the
  procedure has ended. When a procedure ends, its GETs with LOCALs and its LOCATE with LOCALs end too.
- When nothing stands before the first procedure, the program begins with `PROCEDURE Main`.
- `ketch.py -w` tells which procedures change a variable that they haven't declared: often a forgotten LOCAL.

## Like Summer '87

- `=` follows SET EXACT, which is OFF at the start: `"Smith" = "Sm"` is .T., `"Sm" = "Smith"` is .F. Upper and lower case differ.
- A variable that isn't declared is private to the procedure that makes it; procedures it calls see it.
- `DO x WITH y` passes the variable itself, `DO x WITH (y)` and `f(y)` a copy, `f(@y)` the variable.
- `?` shows numbers 10 wide, and the decimals behind that.

- A field of the open table comes before a variable with the same name, but `name = value` always
  changes the variable. `REPLACE` changes the field.
- `VALID` can call a function of the program. .F. keeps the cursor in the field.
  That function can't have a form (GET and READ) of its own yet.

- `SEEK "SM"` finds the first that begins with SM; `SEEK "sm"` finds nothing in an index on `UPPER()`. When
  nothing is found the table is at EOF, or with SOFTSEEK at the next one.
- A loop over all records of a big table is fastest in the order of the file: `SET ORDER TO 0` before it, `SET ORDER TO 1`
  after it. In the order of an index the drive must jump back and forth.
- With `SET DELETED ON` or `SET FILTER`, `GO TOP`, `SKIP`, `SEEK` and all commands with a scope pass over the records
  that don't fit; `GO n` goes to them all the same. A new filter only works from the next move on.
- `REPLACE ... FOR` on the field of the open index moves records while it goes through them, and can miss some.
  Use `SET ORDER TO 0` first.
- An index must be open while its field changes. If it wasn't, make it again with `INDEX ON`.

## PICTURE

`"@functions template"`; either alone too. For example `"@!"`, `"999,999.99"`, `"@R (999) 999-9999"`.

| Functions | |
|---|---|
| `!` | capitals |
| `A` | only letters |
| `K` | the first character typed replaces the whole field |
| `R` | the fixed characters of the template are only on the screen, not in the value |
| `S20` | show 20 characters, and scroll |
| `Z` `B` `(` `X` | numbers: 0 as blanks; to the left; negative in ( ); DB after a negative one |

| Template | |
|---|---|
| `X` `A` `N` `9` `#` | anything; a letter; letter or digit; digit; digit, blank or sign |
| `!` | a capital |
| `L` `Y` | logical: T F Y N; Y N |
| `9` `#` `,` `.` | places of a number |
| `$` `*` | places of a number, shown instead of leading blanks |
| others | stand for themselves |

A template has at most 80 characters. While a number is typed it stands without its commas; they come back
when you leave the field. Not there: `@C @D @E @)` (dates follow `SET DATE`), and `SET CONFIRM OFF`: a full
field waits for RETURN.

`RANGE` works for numbers and dates; one side can be left out: `RANGE 18,`.

## Keys

RETURN and cursor down go to the next field, cursor up to the one before, SHIFT + RETURN ends `READ`.
In a field, typing overwrites from the start, as in Clipper; in a number or a date the first key replaces it all.
INST/DEL takes out the character to the left, SHIFT + INST/DEL makes room, SHIFT + CLR/HOME clears the field.
RUN/STOP is Esc: it leaves `READ` without the change in that field, and a menu with 0. `LASTKEY()` and `INKEY()`
give Clipper's numbers (RUN/STOP 27, RETURN 13).

## Different

- **Saving:** changes reach the disk at `COMMIT`, `CLOSE`, another `USE`, the end of the program (also
  after an error in it), and when 2 KB of changes are waiting. Switching off before that loses them.
- `PACK` writes a new file next to the old one, so there must be room on the disk for both.
- `LOCATE` can't have `NEXT` or `RECORD` yet.
- **Indexes** are `.64X` files, those of C64 BASE, not `.NTX`. The key is one field, and its first 10 characters
  decide the order; `SEEK` checks longer texts in the records themselves. A plain `INDEX ON textfield` is refused,
  because the order is always that of the capitals.
- **A small table is kept in memory** as a whole, if at least 1 KB stays free for texts. Then the order doesn't
  matter for the speed. If the texts need the room later, the changes are saved, and the table is read from the
  disk from then on.
- Tables with **more than 200 records** keep the index on the disk. After changes to the field of the index, the
  next `SEEK`, `GO TOP` or `GO BOTTOM` first saves everything. On a stock 1541 a `SEEK` in a big table takes some 2 to 5 seconds.
- **KETCH.OPEN, KETCH.INDEX, KETCH.SAVE, KETCH.BIG, KETCH.MERGE, KETCH.PRINT, KETCH.FILES and KETCH.COPY** must be on the disk the program came from, and KETCH.GAME if it uses LINE, PLOT, SHAPE, SPRITE, MOVESPRITE, HIT, GLIDE, JOY or SOUND, and KETCH.EXTRA for SAVE SCREEN, SAVESCREEN, SCROLL, ALIAS, INDEXKEY and NEXTKEY, and KETCH.TEXT for SDF and DELIMITED. Parts of the runtime are
  loaded from there: KETCH.INDEX for `INDEX ON` and `PACK`, KETCH.SAVE at the first change to a table, KETCH.MERGE for `SET INDEX`, KETCH.FILES for `FILE()`, KETCH.BIG and KETCH.MERGE
  for indexes that stay on the disk. It saves time to open all tables first, and then the indexes.
- **Dates** are DD/MM/YYYY at the start (`SET DATE BRITISH`), always with four digits of the year. ANSI is YYYY-MM-DD.
- **`GET`:** at most 24 at a time and one line each. At an even column its colour fits exactly.
- **Tables:** at most 32 fields and 512 bytes a record; numbers up to 9 or 10 digits; memo fields can't be read.

- **Numbers are exact decimals**, not floating point: 0.1 + 0.2 is 0.3. At most 6 decimals; without
  decimals up to 2,147,483,647, with two up to 21,474,836.47. A result with too many digits loses
  decimals (rounded); if it is still too big, the program stops.
- **Division** keeps up to 6 decimals and shows 2, or more if one of the numbers has more. So
  `1 / 3 * 3` is 0.999999, shown as 1.00, but `1 / 3 * 3 = 1` is .F.
- **Texts** have at most 255 characters.
- **Limits:** 207 variables and array elements at a time, 248 names, 254 procedures, 32 calls inside each other; 8 `READ`s inside a `VALID`.
- **`SET KEY`** works in `READ`, `MENU TO`, `WAIT` and `ACCEPT`, for at most 24 keys. The procedure gets three values, as in Clipper, but the first two (the
  procedure and the line) are always "" and 0; the third is `READVAR()`, which is only known in a `READ`. A value that was typed is already in the variable.
  The procedure must not have a `READ` or a menu of its own when it is called from one: that ends the first.
- **`KEYBOARD`** keeps at most 80 keys.
- **`RANDOM(n)`** isn't in Clipper: a whole number from 1 to n.
- **A new file never replaces an old one.** `CREATE`, `COPY` and `RENAME` stop with "FILE EXISTS" (Clipper overwrites without asking). Use `ERASE` first.
- `COPY TO` and `APPEND FROM` with `SDF` or `DELIMITED [WITH "c" | BLANK]` make and read text files, `.TXT` if there is no ending: textfile.h. The character of `WITH` must be between quotes; in a text it is written twice.
- `COPY TO` and `APPEND FROM` read the records twice: once to count them. `APPEND FROM` writes the whole
  table to a new file, so the disk needs room for that, and goes to the first record. Fields with the same name are copied, and changed to the other kind if needed.
- An open file can't be erased or renamed. `ERASE` and `RENAME` need the whole name: `ERASE old.dbf`.
- `ADIR(pattern, array)` only gives the names, not the sizes and dates.
- `note = 1` is a comment, because `NOTE` begins one (in Clipper too).
- `RIGHT(text, n)` calculates n twice: mind that when n calls a function of your own that changes something.
- **Arrays** have one dimension, as in Summer '87, and share the 207 variables: an element is one of them. So `DECLARE` with more than there is room for stops with "too many
  variables". `b = a` doesn't copy: both are the same array. An array can't be used any more when the procedure that made it has ended. `[text]` as a text doesn't work directly behind
  a name, except after words such as `SAY`, `WITH`, `TO` and `PICTURE`.
- **`BEGIN SEQUENCE`** also catches errors, not only `BREAK`; `RECOVER` is from Clipper 5. After an error with a table that has an index, open the index again.
- **`SET COLOR`** doesn't know `U`; `*` does nothing, and `I` is black on light grey. Two characters share a pair of colours. Text only gets colours after the first `SET COLOR` in a program.
- **`DATE()`** is empty until `DATE(day)` sets it.
- **`RUN`** starts another Ketch program (NAME.KR on the same disk), not a command of DOS, and doesn't come back. `RUN name WITH text` gives it one text, for `PARAMETERS`. `!` isn't there.
- **`ACHOICE()` and `DBEDIT()`** turn the page at the end of the window instead of scrolling. `+` and `-` are PgDn and PgUp, which the C64 hasn't; HOME and CLR go to the first and last
  record in `DBEDIT()` too. The name of the function must be there as a text, not in a variable. `DBEDIT()` uses eight arguments: the separators and footings of Clipper may be there, but do nothing. A column is the name of a field, or
  `alias->field`, not an expression. `ACHOICE()` takes `.T.`, `.F.` or an array of those, not conditions as texts. Keys of `SET KEY` don't work in them. If your program has a function or file
  with the same name, that one is used.
- **Printing:** `EJECT` sends empty lines up to 66 to a printer, and a form feed to a file: many printers of the C64 have no form feed. Without a printer the
  program stops with "no printer" instead of waiting. The text of `WAIT` is never printed. No `SET MARGIN`, `SET ALTERNATE` or `REPORT FORM`.
- `-` between texts, `**` don't exist. A macro can't be a statement, and `alias->&f` doesn't work. `TYPE()` takes an expression only from a variable.
- **`SAVE SCREEN`** and `SAVESCREEN()` keep the screen as characters: up to 2.5 KB for all of it, so with a table open only a window fits. `SAVESCREEN()` gives an array and not a text, which is gone when the procedure ends.
- **F1** calls a `PROCEDURE Help` from the start only if that has three parameters or more.

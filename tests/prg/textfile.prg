* DISK: comma.txt=tests/data/comma.txt columns.txt=tests/data/columns.txt blanks.txt=tests/data/blanks.txt customer.dbf=samples/customer.dbf:12
* COPY TO and APPEND FROM with SDF and DELIMITED
CREATE TABLE t (name C(6), n N(6,2), d D, ok L, x C(3))
* quotes, a quote in a text, LF or CR alone, empty lines, too few and too many fields, no end of line at the end
APPEND FROM comma DELIMITED
DO Show
ZAP
APPEND FROM columns SDF
DO Show
ZAP
APPEND FROM blanks DELIMITED WITH BLANK
DO Show
* behind what is there; FOR and WHILE are about what is in the line
APPEND FROM comma FOR name = "last" DELIMITED
? RECCOUNT(), RECNO(), name
APPEND FROM (LOWER("COMMA.TXT")) NEXT 1 DELIMITED
? RECCOUNT()
f = "comma"
APPEND FROM &f WHILE n > 0 DELIMITED WITH "'"
? RECCOUNT()
* what is wrong
BEGIN SEQUENCE
   APPEND FROM nothere SDF
RECOVER
   ? MESSAGE()
END
BEGIN SEQUENCE
   APPEND FROM comma FOR name + 1 > 2 DELIMITED
RECOVER
   ? MESSAGE()
END
BEGIN SEQUENCE
   COPY TO comma SDF
RECOVER
   ? MESSAGE()
END
? RECCOUNT(), name
DO There
RETURN

PROCEDURE Show
? RECCOUNT()
DO WHILE .NOT. EOF()
   ? "[" + name + "]", n, d, ok, "[" + x + "]"
   SKIP
ENDDO
RETURN

* There and back: the same
PROCEDURE There
USE customer
INDEX ON UPPER(lastname) TO lx
COPY TO a SDF
COPY TO b.csv DELIMITED
COPY TO c FIELDS lastname, balance, since, active FOR city = "Lyon" .OR. RECNO() = 6 DELIMITED WITH "|"
COPY STRUCTURE TO other
SELECT 2
USE other
APPEND FROM a SDF
APPEND FROM b.csv DELIMITED
SELECT 1
wrong = 0
FOR i = 1 TO 24
   IF i = 1 .OR. i = 13
      GO TOP
   ENDIF
   SELECT 2
   GO i
   SELECT 1
   FOR k = 1 TO FCOUNT()
      f = FIELD(k)
      v = &f
      SELECT 2
      wrong = wrong + IIF(&f == v, 0, 1)
      SELECT 1
   NEXT
   SKIP
NEXT
? "wrong:", wrong
CLOSE DATABASES
CREATE TABLE three (lastname C(16), balance N(8,1), since D, active L)
APPEND FROM c DELIMITED WITH "|"
DO WHILE .NOT. EOF()
   ? lastname, balance, since, active
   SKIP
ENDDO
* longer than what is sent at a time
CREATE TABLE wide (a C(200), b C(200), c N(5))
APPEND BLANK
REPLACE a WITH REPLICATE("abcdefghi,", 20), b WITH REPLICATE('0123"', 40), c WITH -7
COPY TO w1 SDF
COPY TO w2 DELIMITED
APPEND FROM w1 SDF
APPEND FROM w2 DELIMITED
GO 2
? a == REPLICATE("abcdefghi,", 20), b == REPLICATE('0123"', 40), c
SKIP
? a == REPLICATE("abcdefghi,", 20), b == REPLICATE('0123"', 40), c
RETURN

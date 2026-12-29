* DISK: customer.dbf=samples/customer.dbf orders.dbf=samples/orders.dbf
* A whole condition or calculation in a macro. It is translated on the C64: compiler/library/_eval.prg
EXTERNAL Shown
DECLARE part[2]
part[1] = "amount"
part[2] = " + 1"
USE orders
* In the statements that go through the table: the same as written out
f = "paid .AND. amount > 100 .OR. number = 3"
COUNT FOR paid .AND. amount > 100 .OR. number = 3 TO a
COUNT FOR &f TO b
? a, b, a = b .AND. a > 1
w = "amount * 2 - 1"
SUM amount * 2 - 1 TO a
SUM &w TO b
? a, b, a = b
LOCATE FOR &f
n = RECNO()
CONTINUE
? n, RECNO(), FOUND()
GO TOP
r = "RECNO() < 5"
DO WHILE &r
   SKIP
ENDDO
? RECNO()
IF &r
   ? "wrong"
ELSEIF .NOT. &r
   ? "not any more"
ENDIF
DO CASE
CASE &f .AND. .F.
   ? "wrong"
CASE RECNO() = 5 .AND. .NOT. &r
   ? "right"
ENDCASE
REPLACE amount WITH &w FOR &r
SUM amount FOR &r TO b
? b
* &(value), and two in one expression
? &(part[1] + part[2]), &w + &(part[1])
* TYPE(): the kind; UE: it can't be calculated, U: a name that is not there, UI: a function of the program
? TYPE(w), TYPE(f), TYPE(part[1]), TYPE("amount"), TYPE("amount +" + ""), TYPE("nothing + 1" + ""), TYPE("Shown(1)" + "")
s = "Shown(2) + Shown(3)"
? &s
* A filter is kept, also when the variable has another value; each table has its own
g = "paid .AND. amount > 200"
SET FILTER TO &g
g = "nonsense"
COUNT TO a
SELECT 2
USE customer
h = "UPPER(city) = 'L' .AND. RECNO() > 9"
SET FILTER TO &h
COUNT TO b
SELECT orders
COUNT TO c
? a, b, c
SELECT 1
g = ""
SET FILTER TO &g
COUNT TO c
? c = LASTREC()
DO Later
GO TOP
SKIP
? RECNO()
SET FILTER TO
SELECT 2
USE
SELECT 1
* Many texts: the reserve is used again
s = 0
FOR i = 1 TO 12
   t = "RECNO() * " + LTRIM(STR(i)) + IIF(i % 2 = 0, " + LEN('" + REPLICATE("x", 40) + "')", "")
   s = s + &t
   s = s + &w * 0
NEXT
? s, 78 * RECNO() + 240
* What is wrong is told, and can be caught
FOR i = 1 TO 4
   t = SUBSTR("amount +    nothing + 1 paid + 1    1 / 0       ", i * 12 - 11, 12)
   BEGIN SEQUENCE
      ? &t
   RECOVER
      ?? MESSAGE()
   END
NEXT
t = "lastname + 1"
? &t
? "not here"

PROCEDURE Later
LOCAL c := "RECNO() = 2 .OR. RECNO() > 20"
SET FILTER TO &c
RETURN

FUNCTION Shown(n)
? "Shown", n
RETURN n * 10

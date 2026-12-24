* DISK: customer.dbf=samples/customer.dbf:20 orders.dbf=tests/data/orders.dbf
* Two tables at the same time: SELECT, aliases, ->, a lookup for every record
LOCAL n := 0, sum := 0
USE customer
INDEX ON UPPER(lastname) TO names
? SELECT(), RECNO(), TRIM(lastname)
SELECT 0
? SELECT()
USE orders ALIAS o
INDEX ON number TO ordno
? SELECT(), RECCOUNT(), number, TRIM(name), amount
? TRIM(customer->lastname), o->number, o->amount, A->city
SELECT customer
SKIP
? RECNO(), TRIM(lastname), o->number
* a lookup for every order
SELECT o
GO TOP
DO WHILE .NOT. EOF()
   SELECT customer
   SEEK UPPER(TRIM(o->name))
   IF FOUND()
      n = n + 1
      ? o->number, TRIM(o->name), TRIM(city), o->paid, o->day
      REPLACE phone WITH "had " + LTRIM(STR(o->amount, 10, 2))
   ELSE
      ? o->number, "unknown", o->name
   ENDIF
   REPLACE o->paid WITH .T., o->amount WITH o->amount + 1
   sum = sum + o->amount
   SELECT o
   SKIP
ENDDO
? n, sum, SELECT()
COMMIT
* variables with the names of fields
city = "a variable"
number = 5
? M->city, city, M->number, number
SELECT customer
? M->number, number, TRIM(M->city)
* filters and LOCATE belong to their own table
SET FILTER TO RECNO() > 18
GO TOP
SELECT 2
COUNT TO n
LOCATE FOR number > 1002
SELECT 1
COUNT TO k
SELECT 2
CONTINUE
? n, k, number, FOUND()
CLOSE DATABASES
? SELECT(), number
USE orders
? amount, paid
SELECT a
USE customer
LOCATE FOR phone = "had"
? TRIM(lastname), phone
? orders->amount, customer->phone

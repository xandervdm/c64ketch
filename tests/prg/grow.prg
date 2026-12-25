* DISK: customer.dbf=samples/customer.dbf:20
* An index in memory that must grow while records are added
USE customer
INDEX ON UPPER(lastname) TO names
FOR i = 1 TO 60
   APPEND BLANK
   REPLACE lastname WITH SUBSTR("QWERTYUIOPASDFGHJKLZXCVBNM", i % 26 + 1, 1) + STR(i, 3), balance WITH i
NEXT
? LASTREC()
last = ""
n = 0
wrong = 0
GO TOP
DO WHILE .NOT. EOF()
   IF UPPER(lastname) < last
      wrong = wrong + 1
   ENDIF
   last = UPPER(lastname)
   n = n + 1
   SKIP
ENDDO
? n, wrong
SEEK "Q 26"
? FOUND(), balance
SEEK "M 25"
? FOUND(), balance

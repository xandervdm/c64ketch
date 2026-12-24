* DISK: customer.dbf=samples/customer.dbf
* One table: moving, reading, changing. (Checked against the file with Python in tests/session.py)
city = "a variable"
? city
USE customer
? RECNO(), LASTREC(), EOF(), BOF(), DELETED()
? lastname + "|", LEN(lastname), balance, since, active
? city + "|"                      && the field comes first
city = "changed"                  && but = changes the variable
? TRIM(city)
SKIP
? RECNO(), TRIM(lastname), balance * 2
SKIP -5
? RECNO(), BOF(), EOF()
SKIP 1000
? RECNO(), EOF(), "[" + lastname + "]", balance, EMPTY(since)
SKIP
? RECNO(), EOF()
SKIP -1
? RECNO(), EOF(), TRIM(lastname)
GO 7
? RECNO(), TRIM(lastname)
GO BOTTOM
? RECNO()
GO TOP
? RECNO()
n = 0
sum = 0
DO WHILE .NOT. EOF()
   IF balance > 1000 .AND. active
      n = n + 1
      sum = sum + balance
   ENDIF
   SKIP
ENDDO
? n, sum
GO 3
REPLACE lastname WITH "Longer than sixteen", balance WITH balance + 0.05, since WITH CTOD("29/02/2024"), active WITH .F.
DELETE
SKIP
SKIP -1
? lastname + "|", balance, since, active, DELETED(), DTOS(since), DTOC(since) + "|"
RECALL
? DELETED()
? since > CTOD("28.2.2024"), since = CTOD("29/2/24"), CTOD("30/2/2024") = CTOD("")
balance = 5                       && a variable; the field hides it
? balance
DO Show WITH lastname
* So many new records that the work buffer is full several times
FOR i = 1 TO 60
   APPEND BLANK
   REPLACE lastname WITH "New " + LTRIM(STR(i)), balance WITH i / 4
NEXT
? RECNO(), LASTREC(), TRIM(lastname), balance
GO 3
REPLACE phone WITH "last change"
USE
? city, balance                   && the variables are back
USE CUSTOMER.DBF
? LASTREC()
GO 101
? TRIM(lastname), balance
GO 3
? phone
QUIT

PROCEDURE Show
PARAMETERS city
? TRIM(city)                      && a parameter with the name of a field: the field
PRIVATE phone
phone = 1
? TRIM(phone)
RETURN

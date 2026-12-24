* DISK: customer.dbf=samples/customer.dbf
* Commands for many records. (The numbers are checked with Python in tests/session.py)
USE customer
COUNT TO n
? n, EOF()
COUNT FOR balance > 1000 TO n
? n
COUNT TO n FOR country = "New Zealand" .AND. active
? n
SUM balance TO total
? total
SUM balance, balance * 2 TO balance, twice FOR active
USE
? balance, twice
USE customer
AVERAGE balance TO mean
? mean
AVERAGE balance TO mean FOR .F.
? mean
GO 10
COUNT NEXT 5 TO n
? n, RECNO()
GO 38
COUNT REST TO n
? n
GO 5
COUNT WHILE RECNO() < 9 TO n
? n, RECNO()
LOCATE FOR city = "Auckland"
? FOUND(), RECNO(), TRIM(lastname)
CONTINUE
? FOUND(), RECNO()
k = 0
LOCATE FOR balance = 0
DO WHILE FOUND()
   k = k + 1
   CONTINUE
ENDDO
? k, EOF()
DELETE FOR balance = 0
COUNT FOR DELETED() TO n
? n
SET DELETED ON
COUNT TO n
? n
GO 4
? DELETED(), RECNO()              && GO goes there all the same
SKIP -1
? RECNO()
SKIP
? RECNO()
GO TOP
SKIP -1
? BOF(), RECNO()
INDEX ON UPPER(lastname) TO names
SEEK "KOWALSKI"
? FOUND(), EOF()                  && number 4 is deleted
SEEK "SMITH"
? FOUND(), RECNO()
GO 4
RECALL
SEEK "KOWALSKI"
? FOUND(), RECNO()
DELETE
SET INDEX TO
SET FILTER TO country = "Japan" .OR. balance > 5000
GO TOP
DO WHILE .NOT. EOF()
   ?? RECNO()
   SKIP
ENDDO
? 
SET FILTER TO
SET DELETED OFF
REPLACE balance WITH balance + 1, city WITH UPPER(city) FOR country = "Japan"
REPLACE NEXT 2 phone WITH "none"
GO 1
REPLACE NEXT 2 phone WITH "none"
REPLACE RECORD 7 phone WITH "seven"
REPLACE ALL firstname WITH "X" WHILE RECNO() < 3
SET INDEX TO names
PACK
? LASTREC(), RECNO(), TRIM(lastname)
COUNT TO n
? n
? "ab " = "ab", "abc" = "ab", "ab" == "ab "
SET EXACT ON
? "ab " = "ab", "abc" = "ab", "ab" == "ab ", "" = "a", "a" = ""
SET DATE AMERICAN
? CTOD("12/24/2026")
SET DATE BRITISH
? CTOD("24/12/2026")
next = 3
record = next + 1
? record

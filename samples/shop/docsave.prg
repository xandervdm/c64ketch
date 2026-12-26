* Write it. An invoice also takes the goods from the stock, and the customer owes the money.
* In two halves, each with its COMMIT: there is no room for four tables with 15 lines in memory
PROCEDURE DocSave
LOCAL i, at, n
DO Tell WITH "Saving ..."
DO Totals
SELECT 1
USE invoice
IF _no = 0                                      && the number after the last one of this kind
   _no = IIF(_kind = "Q", _nextq, _nexti)
   GO BOTTOM
   DO WHILE .NOT. BOF() .AND. .NOT. EOF()
      IF kind = _kind
         _no = MAX(_no, number + 1)
         EXIT
      ENDIF
      SKIP -1
   ENDDO
ENDIF
SELECT 2
USE line
IF _old > 0                                     && a quote that is changed: its old lines go
   SELECT 1
   GO _old
   at = first
   n = lines
   SELECT 2
   FOR i = at TO at + n - 1
      GO i
      DELETE
   NEXT
ENDIF
at = LASTREC() + 1
FOR i = 1 TO _n
   APPEND BLANK
   REPLACE kind WITH _kind, number WITH _no, text WITH _t[i], qty WITH _q[i], price WITH _p[i], article WITH _r[i]
NEXT
SELECT 1
IF _quote > 0
   GO _quote
   REPLACE state WITH "D"                       && the quote is done
ENDIF
IF _old > 0
   GO _old
ELSE
   APPEND BLANK
   REPLACE paid WITH 0
ENDIF
REPLACE number WITH _no, kind WITH _kind, day WITH _day, custno WITH _cust, name WITH _name, due WITH _due, ref WITH _ref
REPLACE net WITH _net, tax WITH _tax, total WITH _total, first WITH at, lines WITH _n
_rec = RECNO()
DO Save WITH ""
CLOSE DATABASES
IF _kind = "I"
   SELECT 1
   USE article
   SELECT 2
   USE customer
   SELECT 1
   FOR i = 1 TO _n
      IF _r[i] > 0
         GO MIN(_r[i], LASTREC())
         IF .NOT. code == LEFT(_t[i], 10)       && other articles were deleted since: it has moved
            LOCATE FOR code == LEFT(_t[i], 10)
         ENDIF
         IF minimum > 0                         && 0: no stock is kept
            REPLACE stock WITH stock - _q[i]
         ENDIF
      ENDIF
   NEXT
   SELECT 2
   DO FindNo WITH _cust
   IF number = _cust
      REPLACE owes WITH owes + _total, last WITH _day
   ENDIF
   DO Save WITH ""
   CLOSE DATABASES
ENDIF
SELECT 1
RETURN

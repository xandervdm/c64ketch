* Note a payment of invoice _no: in the invoice, with the customer, and in the list of payments. In two halves: there is no room
* for three tables
PROCEDURE PayOne
LOCAL left := _total - _paid, d := DATE(), a, w
a = left
DO Title WITH "Payment of invoice " + LTRIM(STR(_no))
@ 4, 6 SAY "Customer      " + _name
@ 5, 6 SAY "Invoice     " + Money(_total)
@ 6, 6 SAY "Paid before " + Money(_paid)
SET COLOR TO GR+/B
@ 7, 6 SAY "Still to pay" + Money(left)
SET COLOR TO W+/B
IF left < 0
   @ 8, 6 SAY "It is less than nothing: this is what you pay back."
ENDIF
@ 10, 6 SAY "Date          " GET d VALID .NOT. EMPTY(d)
@ 11, 6 SAY "Amount        " GET a PICTURE "9999999.99"
DO Tell WITH "RETURN: next field.  RUN/STOP: leave"
READ
IF LASTKEY() = 27 .OR. a = 0
   RETURN
ENDIF
IF (left > 0 .AND. a > left) .OR. (left < 0 .AND. a < left)
   IF Ask("That is more than what is to pay. Is it right (Y/N)?", "YN") <> "Y"
      RETURN
   ENDIF
ENDIF
w = Ask("How: to the (B)ank, in (C)ash, or (O)ther?", "BCO")
IF w = " "
   RETURN
ENDIF
w = IIF(w = "B", "Bank", IIF(w = "C", "Cash", "Other"))
DO Tell WITH "Saving ..."
* The first half: the payment itself, and the invoice. One COMMIT writes both
SELECT 2
DO Open WITH "payment"
APPEND BLANK
REPLACE invoice WITH _no, day WITH d, custno WITH _cust, name WITH _name, amount WITH a, how WITH w
SELECT 1
USE invoice
GO _rec
REPLACE paid WITH paid + a
DO Save WITH ""
CLOSE DATABASES
* The second half: the customer owes less
USE customer
DO FindNo WITH _cust
IF number = _cust
   REPLACE owes WITH owes - a
   DO Save WITH ""
ENDIF
USE
RETURN

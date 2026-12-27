* All orders of this customer. (With thousands of orders, an index on the name and SEEK would be better)
PROCEDURE ShowOrders
LOCAL y := 15
@ 14, 4 SAY " Order  Day             Amount"
SELECT orders
* LOCATE finds the first one, CONTINUE the next one, until FOUND() is .F.
LOCATE FOR name == customer->lastname
DO WHILE FOUND() .AND. y < 23
   @ y, 4 SAY STR(number, 6) + "  " + DTOC(day) + Money(amount) + IIF(paid, "", "  open")
   y = y + 1
   CONTINUE
ENDDO
SELECT customer
Ask("Press RETURN.", CHR(13))
RETURN

* A new order for a customer
* It shows: a form, calculating with exact decimals, and changing two tables at the same time
PROCEDURE NewOrder
LOCAL no, date := today, net := 0.00, vat := 21.0, total
DO Title WITH "ENTER AN ORDER"
IF .NOT. Pick()
   RETURN
ENDIF
SELECT orders
GO BOTTOM                               && the last one has the highest number
no = number + 1
@ 6, 4 SAY "Customer   " + TRIM(customer->firstname) + " " + TRIM(customer->lastname) + ", " + customer->city
@ 7, 4 SAY "Order      " + LTRIM(STR(no))
@ 9, 4 SAY "Day        " GET date RANGE today - 60, today
@ 10, 4 SAY "Amount     " GET net PICTURE "99,999.99" RANGE 0.01, 80000
@ 11, 4 SAY "VAT %      " GET vat PICTURE "99.9" RANGE 0, 25
READ
IF LASTKEY() = 27
   RETURN
ENDIF
* Money: round once, at the end. Numbers are exact decimals, so 0.1 + 0.2 is 0.3
total = ROUND(net * (1 + vat / 100), 2)
@ 13, 4 SAY "VAT        " + Money(total - net)
@ 14, 4 SAY "Total      " + Money(total)
@ 15, 4 SAY "To be paid before " + DTOC(date + terms)
IF Ask("Save this order (Y/N)?", "YN") = "Y"
   * The order goes into its own table, and the amount is added to what the customer owes, with customer->
   APPEND BLANK
   REPLACE number WITH no, name WITH customer->lastname, day WITH date, amount WITH total, paid WITH .F., ;
           customer->balance WITH customer->balance + total
   COMMIT
   IF Ask("Print the invoice (Y/N)?", "YN") = "Y"
      DO Invoice WITH no
   ENDIF
ENDIF
RETURN

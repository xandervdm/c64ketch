* Find a customer, and look at it, change it, delete it, or see its orders
PROCEDURE Find
LOCAL key := " "
DO Title WITH "FIND A CUSTOMER"
IF .NOT. Pick()
   RETURN
ENDIF
DO WHILE .T.
   @ 3, 0 CLEAR
   @ 5, 4 SAY "Name     " + lastname
   @ 6, 4 SAY "First    " + firstname
   @ 7, 4 SAY "Company  " + company
   @ 8, 4 SAY "City     " + city
   @ 9, 4 SAY "Country  " + country
   @ 10, 4 SAY "Phone    " + phone
   @ 11, 4 SAY "Balance  " + LTRIM(Money(balance))
   @ 12, 4 SAY "Since    " + DTOC(since) + ", " + LTRIM(STR(INT((today - since) / 365.25))) + " years"
   @ 5, 50 SAY IIF(DELETED(), "DELETED", IIF(active, "", "not active"))
   key = Ask("Change, Delete or recall, Orders, Next, Previous, Leave?", "CDONPL")
   DO CASE
   CASE key = "C"
      DO Change
   CASE key = "D"
      IF DELETED()
         RECALL
      ELSEIF StillOpen() > 0
         Ask("This customer has open orders. Press RETURN.", CHR(13))
      ELSE
         DELETE
      ENDIF
   CASE key = "O"
      DO ShowOrders
   CASE key = "N"
      SKIP
      IF EOF()
         GO BOTTOM
      ENDIF
   CASE key = "P"
      SKIP -1
   OTHERWISE
      EXIT
   ENDCASE
ENDDO
COMMIT
RETURN

* The GETs work on the fields themselves
PROCEDURE Change
LOCAL old := lastname, new
@ 5, 4 SAY "Name     " GET lastname VALID .NOT. EMPTY(lastname)
@ 6, 4 SAY "First    " GET firstname
@ 7, 4 SAY "Company  " GET company
@ 8, 4 SAY "City     " GET city
@ 9, 4 SAY "Country  " GET country
@ 10, 4 SAY "Phone    " GET phone
@ 13, 4 SAY "Active   " GET active PICTURE "Y"
@ 23, 2 CLEAR TO 23, 77
@ 23, 2 SAY "RETURN goes through the fields, RUN/STOP leaves."
READ
new = lastname
IF .NOT. new == old
   SELECT orders                        && the orders have the name too
   REPLACE name WITH new FOR name == old
   SELECT customer
ENDIF
RETURN

* What this customer still has to pay for orders
FUNCTION StillOpen()
LOCAL sum
SELECT orders
SUM amount TO sum FOR name == customer->lastname .AND. .NOT. paid
SELECT customer
RETURN sum

* All orders of this customer. (With thousands of orders, an index on the name and SEEK would be better)
PROCEDURE ShowOrders
LOCAL y := 15
@ 14, 4 SAY " Order  Day             Amount"
SELECT orders
LOCATE FOR name == customer->lastname
DO WHILE FOUND() .AND. y < 23
   @ y, 4 SAY STR(number, 6) + "  " + DTOC(day) + Money(amount) + IIF(paid, "", "  open")
   y = y + 1
   CONTINUE
ENDDO
SELECT customer
Ask("Press RETURN.", CHR(13))
RETURN

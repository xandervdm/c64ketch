* Orders that have been paid
PROCEDURE Payment
LOCAL no
SELECT orders
DO WHILE .T.
   DO Title WITH "PAYMENTS"
   no = 0
   @ 4, 4 SAY "Order number (0 = back):" GET no PICTURE "999999"
   READ
   IF no = 0 .OR. LASTKEY() = 27
      EXIT
   ENDIF
   LOCATE FOR number = no
   IF .NOT. FOUND()
      Ask("There is no such order. Press RETURN.", CHR(13))
      LOOP
   ENDIF
   @ 6, 4 SAY "Customer   " + name
   @ 7, 4 SAY "Day        " + DTOC(day) + ", " + LTRIM(STR(today - day)) + " days ago"
   @ 8, 4 SAY "Amount     " + LTRIM(Money(amount))
   IF paid
      Ask("This order has been paid already. Press RETURN.", CHR(13))
   ELSEIF Ask("Has it been paid (Y/N)?", "YN") = "Y"
      REPLACE paid WITH .T.
      SELECT customer
      SEEK UPPER(orders->name)
      IF FOUND()
         REPLACE balance WITH balance - orders->amount
      ENDIF
      SELECT orders
      COMMIT
   ENDIF
ENDDO
RETURN

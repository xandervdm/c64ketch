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
   key = Ask("(C)hange   (D)elete or recall   (O)rders   (N)ext   (P)revious   (L)eave", "CDONPL")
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

* What must be ordered: on the screen, and on paper or in a file if you want
PROCEDURE OrderList
LOCAL key
SET FILTER TO stock < minimum
DO Lines
?
? "Print this list (Y/N)?"
key = UPPER(CHR(INKEY(0)))
IF key = "Y"
   IF .NOT. ISPRINTER()
      SET PRINTER TO orders             && no printer: a text file, ORDERS.PRN
   ENDIF
   SET PRINT ON
   DO Lines
   SET PRINT OFF
   EJECT
   SET PRINTER TO
ENDIF
SET FILTER TO
RETURN

* The list itself: once for the screen, and once for the printer
PROCEDURE Lines
LOCAL n := 0, cost := 0.00, many
DO Title WITH "TO BE ORDERED"
?
? "Code   Article                       Order      Price       Cost  Ordered"
? REPLICATE("-", 76)
GO TOP
DO WHILE .NOT. EOF()
   many = minimum * 2 - stock           && so that we have twice the minimum again
   ? code, name, many, TRANSFORM(price, "999,999.99"), TRANSFORM(many * price, "999,999.99") + "  " + DTOC(ordered)
   n = n + 1
   cost = cost + many * price
   SKIP
ENDDO
? REPLICATE("-", 76)
? LTRIM(STR(n)) + " articles, together " + LTRIM(TRANSFORM(cost, "999,999.99"))
RETURN

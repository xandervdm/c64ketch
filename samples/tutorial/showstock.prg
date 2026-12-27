* All articles, in the order of their names
PROCEDURE ShowStock
LOCAL worth := 0.00
DO Heading
GO TOP
DO WHILE .NOT. EOF()
   IF ROW() > 20
      ?
      WAIT "A key for more ..."
      DO Heading
   ENDIF
   ? code, name, stock, minimum, price, IIF(stock < minimum, "  LOW", "")
   worth = worth + stock * price
   SKIP
ENDDO
?
? "All of it is worth " + LTRIM(TRANSFORM(worth, "999,999.99"))
?
WAIT "Press a key"
RETURN

* The top of each page
PROCEDURE Heading
   DO Title WITH "THE STOCK"
   @ 5, 0 SAY "Code   Article                       Stock    Minimum         Price"
RETURN

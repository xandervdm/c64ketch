* The articles that the list shows, on paper: with what the stock is worth, or what must be ordered
PROCEDURE GoodsList
LOCAL l := 0, page := 0, worth := 0, n := 0
IF .NOT. ISPRINTER()
   DO Warn WITH "There is no printer."
   RETURN
ENDIF
DO Tell WITH "Printing ..."
GO TOP
SET DEVICE TO PRINT
* SET FILTER still works: so this prints what the list showed
DO WHILE .NOT. EOF()
   IF l = 0
      page = page + 1
      @ 1, 0 SAY _shop
      @ 1, 60 SAY DTOC(DATE()) + "  page " + LTRIM(STR(page))
      @ 3, 0 SAY "Code"
      @ 3, 11 SAY "Description"
      @ 3, 44 SAY "Stock"
      @ 3, 52 SAY "Minimum"
      @ 3, 64 SAY "Cost"
      @ 3, 74 SAY "Worth"
      l = 5
   ENDIF
   @ l, 0 SAY code
   @ l, 11 SAY descr
   @ l, 41 SAY STR(stock, 8, 2)
   @ l, 51 SAY STR(minimum, 8, 2)
   @ l, 60 SAY STR(cost, 8, 2)
   @ l, 69 SAY STR(ROUND(MAX(stock, 0) * cost, 2), 10, 2)
   worth = worth + ROUND(MAX(stock, 0) * cost, 2)
   n = n + 1
   l = l + 1
   IF l > 60
      EJECT
      l = 0
   ENDIF
   SKIP
ENDDO
@ l + 1, 0 SAY LTRIM(STR(n)) + " articles"
@ l + 1, 69 SAY STR(worth, 10, 2)
EJECT
SET DEVICE TO SCREEN
GO TOP
RETURN

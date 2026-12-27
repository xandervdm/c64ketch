* Goods that come in or go out without an invoice, or a new count
PROCEDURE InOut
* A stock is only a number in the article. An invoice changes it too: see docsave.prg
LOCAL k := Ask("Goods (I)n, goods (O)ut, or a new (C)ount of " + TRIM(code) + "?", "IOC"), n := 0.00
IF k = " "
   RETURN
ENDIF
DO Tell WITH IIF(k = "C", "How many are there now?", "How many " + IIF(k = "I", "come in?", "go out?"))
@ 23, 30 GET n PICTURE "99999.99" RANGE 0,
READ
IF LASTKEY() <> 27
   REPLACE stock WITH IIF(k = "C", n, IIF(k = "I", stock + n, stock - n))
   DO Save WITH "artcode"
ENDIF
RETURN

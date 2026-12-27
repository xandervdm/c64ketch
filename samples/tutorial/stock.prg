* The stock of a small shop: the program of docs/TUTORIAL.md
LOCAL choice := 1
USE stock
IF FILE("stkname.64x")
   SET INDEX TO stkname
ELSE
   INDEX ON UPPER(name) TO stkname
ENDIF
DO WHILE choice <> 0 .AND. choice <> 5
   DO Title WITH "OUR SHOP"
   @ 6, 30 PROMPT "(S)how the stock   "
   @ 7, 30 PROMPT "(N)ew article      "
   @ 8, 30 PROMPT "(C)hange an article"
   @ 9, 30 PROMPT "(O)rder list       "
   @ 11, 30 PROMPT "(L)eave            "
   @ 14, 30 SAY LTRIM(STR(LASTREC())) + " articles"
   MENU TO choice
   DO CASE
   CASE choice = 1
      DO ShowStock
   CASE choice = 2
      DO NewArt
   CASE choice = 3
      DO ChangeArt
   CASE choice = 4
      DO OrderList
   ENDCASE
ENDDO
CLOSE DATABASES
CLEAR
? "Goodbye."
RETURN

* An empty screen with a heading
PROCEDURE Title(text)
   CLEAR
   @ 1, 2 TO 3, 77
   @ 2, 5 SAY text
RETURN

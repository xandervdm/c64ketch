* SHOP: customers, articles, quotes and invoices for a small business. This is the menu, with the settings.
* The parts are programs of their own (people.prg, goods.prg ...), so each has the memory for itself.
* At the first start it makes its tables. The other programs come back with RUN shop WITH "2Kiwi Boats": the choice in the
* menu, and the name of the business.
PARAMETERS from
LOCAL choice := 1, today
SET PROCEDURE TO common
PUBLIC _new
_new = PCOUNT() = 0 .AND. .NOT. FILE("settings.dbf")
IF _new
   DO MakeAll
ENDIF
DO Start WITH "Menu", IIF(PCOUNT() > 0, SUBSTR(from, 2), "")
IF EMPTY(DATE())
   DO AskDate
ENDIF
IF _new
   DO Settings
ENDIF
IF PCOUNT() > 0
   choice = VAL(LEFT(from, 1))
ENDIF
DO WHILE .T.
   DO Title WITH ""
   @ 5, 29 TO 16, 52
   @ 6, 32 PROMPT "Customers         "
   @ 7, 32 PROMPT "Articles and stock"
   @ 8, 32 PROMPT "Quotes, invoices  "
   @ 9, 32 PROMPT "Payments, totals  "
   @ 11, 32 PROMPT "Settings          "
   @ 12, 32 PROMPT "Today is ...      "
   @ 13, 32 PROMPT "DBU: the tables   "
   @ 15, 32 PROMPT "Leave             "
   DO Tell WITH "Cursor keys and RETURN, or the first letter"
   MENU TO choice
   DO CASE
   CASE choice = 1
      RUN people WITH _shop
   CASE choice = 2
      RUN goods WITH _shop
   CASE choice = 3 .OR. choice = 4
      DO Warn WITH "This part is still being made."
   CASE choice = 5
      DO Settings
   CASE choice = 6
      DO AskDate
   CASE choice = 7
      IF FILE("dbu.kr")
         RUN dbu WITH "shop"
      ENDIF
      DO Warn WITH "DBU isn't on this disk."
   CASE choice = 8
      EXIT
   ENDCASE
   choice = MAX(choice, 1)
ENDDO
SET COLOR TO
CLEAR
? "Goodbye."
RETURN

* Payments, and lists with totals: who owes money, what to order, the tax
* It shows: one way to make lists for the screen, the printer and a file. Each list calls Report, Out for every line, and Done
PARAMETERS shop
LOCAL choice := 1
SET PROCEDURE TO common
SET PROCEDURE TO changes
DO Start WITH "Payments and totals", IIF(PCOUNT() > 0, shop, "")
PUBLIC _rec, _no, _cust, _name, _total, _paid
PUBLIC _title, _head, _line, _page, _paper, _stop
SET DELETED ON
_rec = 0
DO WHILE choice > 0 .AND. choice < 6
   DO Title WITH ""
   @ 5, 26 TO 13, 53
   @ 6, 28 PROMPT "(P)ayment received      "
   @ 7, 28 PROMPT "(L)ast payments         "
   @ 8, 28 PROMPT "(W)ho owes money        "
   @ 9, 28 PROMPT "(O)rder: what to buy    "
   @ 10, 28 PROMPT "(T)otals and tax        "
   @ 12, 28 PROMPT "(M)ain menu             "
   DO Tell WITH "Press the letter in brackets, or use the cursor keys and RETURN"
   MENU TO choice
   DO CASE
   CASE choice = 1
      DO PayIn
   CASE choice = 2
      DO PayList
   CASE choice = 3
      DO Owing
   CASE choice = 4
      DO ToBuy
   CASE choice = 5
      DO Totals
   ENDCASE
ENDDO
RUN shop WITH "4" + _shop

* Open a table. If it isn't there the disk is from before there were payments: the menu makes it
PROCEDURE Open(file)
BEGIN SEQUENCE
   USE (file)
RECOVER
   RUN shop WITH "M" + _shop
END
RETURN

* An amount as it is shown everywhere
FUNCTION Money(x)
RETURN TRANSFORM(x, "9,999,999.99")

* A list, on the screen or on paper: Report, then Out for every line, and Done. .F.: the user doesn't want it
FUNCTION Report(title, head)
LOCAL to := Ask("On the (S)creen, on (P)aper, or to a (F)ile?", "SPF")
IF to = "P" .AND. .NOT. ISPRINTER()
   DO Warn WITH "There is no printer."
   to = " "
ENDIF
IF to = " "
   RETURN .F.
ENDIF
_title = title
_head = head
_page = 0
_paper = to <> "S"
_stop = .F.
IF to = "F"
   SET PRINTER TO report.txt
ENDIF
IF _paper
   DO Tell WITH "Printing ..."
   SET DEVICE TO PRINT
ENDIF
DO NewPage
RETURN .T.

* The top of a page, on paper or on the screen
PROCEDURE NewPage
_page = _page + 1
IF _paper
   IF _page > 1
      EJECT
   ENDIF
   @ 1, 2 SAY _shop
   @ 1, 58 SAY DTOC(DATE()) + "  page " + LTRIM(STR(_page))
   @ 3, 2 SAY _title
   @ 5, 2 SAY _head
   @ 6, 2 SAY REPLICATE("-", 76)
   _line = 7
ELSE
   DO Title WITH _title
   @ 2, 2 SAY _head
   @ 3, 2 TO 3, 77
   _line = 4
ENDIF
RETURN

* One line of the list. After RUN/STOP nothing more comes
PROCEDURE Out(s)
IF _line > IIF(_paper, 60, 21)
   IF .NOT. _paper
      _stop = Ask("RETURN: more   RUN/STOP: enough", CHR(13)) = " "
   ENDIF
   IF .NOT. _stop
      DO NewPage
   ENDIF
ENDIF
IF .NOT. _stop
   @ _line, 2 SAY s
   _line = _line + 1
ENDIF
RETURN

* The end of a list: the last page out, or wait for a key
PROCEDURE Done
IF _paper
   SET DEVICE TO SCREEN
   EJECT
   SET PRINTER TO
ELSEIF .NOT. _stop
   Ask("RETURN: back to the menu", CHR(13))
ENDIF
RETURN

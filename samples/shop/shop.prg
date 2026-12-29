* SHOP: customers, articles, quotes and invoices for a small business. This is the menu, with the settings.
* The parts are programs of their own (people.prg, goods.prg ...), so each has the memory for itself.
* At the first start it makes its tables. The other programs come back with RUN shop WITH "2Kiwi Boats": the choice in the
* menu, and the name of the business. "M" instead of a number: a table is missing.
* It shows: a big program in six parts. RUN starts another one, with an empty memory; the text behind WITH is all that goes along
PARAMETERS from
LOCAL choice := 1, today
SET PROCEDURE TO common                         && what is in common.prg belongs to this program too
SET PROCEDURE TO changes
PUBLIC _new
_new = PCOUNT() = 0 .AND. .NOT. FILE("settings.dbf")
IF _new
   SET COLOR TO W+/B, N/W, B
   CLEAR
   @ 6, 10 SAY "Welcome! This program keeps the customers, articles and stock of a small"
   @ 7, 10 SAY "business. You can look around with an example first, a shop for boats."
   @ 8, 10 SAY "Later you empty it and begin with your own: see the menu."
   DO NewData WITH Ask("Begin with the example (Y/N)?", "YN") = "Y"
ENDIF
DO Start WITH "Main menu", IIF(PCOUNT() > 0, SUBSTR(from, 2), "")
IF EMPTY(DATE())
   DO AskDate
ENDIF
IF _new
   DO Settings
ENDIF
IF PCOUNT() > 0
   IF LEFT(from, 1) = "M"
      DO Tell WITH "Making the tables that are not there yet ..."
      DO MakeAll                                && only here: a .KP file belongs to one program
   ENDIF
   choice = MAX(VAL(LEFT(from, 1)), 1)          && the bar in the menu where it was
ENDIF
DO WHILE .T.
   DO Title WITH ""
   @ 5, 28 TO 17, 51
   @ 6, 30 PROMPT "(C)ustomers         "
   @ 7, 30 PROMPT "(A)rticles and stock"
   @ 8, 30 PROMPT "(Q)uotes, invoices  "
   @ 9, 30 PROMPT "(P)ayments, totals  "
   @ 10, 30 PROMPT "(F)iles for the PC  "
   @ 12, 30 PROMPT "(S)ettings          "
   @ 13, 30 PROMPT "(T)oday is ...      "
   @ 14, 30 PROMPT "(E)xample, or empty "
   @ 16, 30 PROMPT "(L)eave             "
   DO Tell WITH "Press the letter in brackets, or use the cursor keys and RETURN"
   MENU TO choice
   DO CASE
   CASE choice = 1
      RUN people WITH _shop
   CASE choice = 2
      RUN goods WITH _shop
   CASE choice = 3
      RUN invoice WITH _shop
   CASE choice = 4
      RUN money WITH _shop
   CASE choice = 5
      RUN pcfiles WITH _shop
   CASE choice = 6
      DO Settings
   CASE choice = 7
      DO AskDate
   CASE choice = 8
      DO EmptyAll
   CASE choice = 9
      EXIT
   ENDCASE
   choice = MAX(choice, 1)
ENDDO
SET COLOR TO
CLEAR
? "Goodbye."
RETURN

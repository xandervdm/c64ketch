* The articles of the shop, and how many there are
* It shows: DBEDIT() with columns of our own, and a function for the keys
PARAMETERS shop
SET PROCEDURE TO common
SET PROCEDURE TO changes
DO Start WITH "Articles and stock", IIF(PCOUNT() > 0, shop, "")
PUBLIC _again
USE article
DO Order WITH "artcode", "code"
DECLARE _c[6], _h[6]
_c[1] = "code"
_c[2] = "descr"
_c[3] = "price"
_c[4] = "stock"
_c[5] = "minimum"
_h[1] = "Code"
_h[2] = "Description"
_h[3] = "Price"
_h[4] = "Stock"
_h[5] = "Minimum"
IF LASTREC() = 0
   DO Article WITH .T.
ENDIF
_again = .T.
* GoodsKey ends the list (0) to show one article; _again tells to come back to it
DO WHILE _again
   DO Title WITH ""
   DO GoodsHelp
   _again = .F.
   DBEDIT(2, 0, 21, 79, _c, "GoodsKey", "", _h)
ENDDO
USE
RUN shop WITH "2" + _shop

* The keys, at the bottom
PROCEDURE GoodsHelp
DO Keys WITH "RETURN: look or change   (N)ew   (F)ind a code   find a (T)ext   (I)n or out", "(W)hat to order   (P)rint   (D)elete   + - HOME CLR: move   RUN/STOP: leave"
RETURN

* A key in the list
FUNCTION GoodsKey(what, col)
LOCAL k := LASTKEY(), s, n
IF what < 4
   RETURN 1
ENDIF
IF k = 27
   RETURN 0
ENDIF
k = IIF(k = 13, "R", UPPER(CHR(k)))
IF EOF() .AND. k $ "RTID"
   RETURN 1
ENDIF
DO CASE
CASE k = "N" .OR. k = "R"
   DO Article WITH k = "N"
   _again = .T.
   RETURN 0
CASE k = "F"
   s = UPPER(Line("The code, or how it begins:", 10))
   IF .NOT. EMPTY(s)
      SET SOFTSEEK ON                           && if there is no such code: the next one
      SEEK s
      SET SOFTSEEK OFF
      IF EOF()
         GO BOTTOM
      ENDIF
   ENDIF
CASE k = "T"
   s = UPPER(Line("A word in the description:", 20))
   IF .NOT. EMPTY(s)
      * From the next one to the end, and then once from the beginning
      n = RECNO()
      DO Tell WITH "Looking ..."
      SKIP
      LOCATE REST FOR s $ UPPER(descr)
      IF .NOT. FOUND()
         GO TOP
         LOCATE REST FOR s $ UPPER(descr)
         IF .NOT. FOUND()
            GO n
            DO Warn WITH "Not found."
         ENDIF
      ENDIF
   ENDIF
CASE k = "I"
   DO InOut
CASE k = "W"
   IF Ask("Only what must be ordered (Y/N)?", "YN") = "Y"
      SET FILTER TO stock < minimum
   ELSE
      SET FILTER TO
   ENDIF
   GO TOP
   DO GoodsHelp
   RETURN 2
CASE k = "P"
   DO GoodsList
   DO GoodsHelp
   RETURN 2
CASE k = "D"
   IF Ask("Delete " + TRIM(code) + " for good (Y/N)?", "YN") = "Y"
      DELETE
      PACK
      GO TOP
      DO GoodsHelp
      RETURN 2
   ENDIF
OTHERWISE
   RETURN 1
ENDCASE
DO GoodsHelp
RETURN 1

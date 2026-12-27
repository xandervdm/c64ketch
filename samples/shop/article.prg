* One article on the screen: a new one, or the current one
* The GETs work on the fields of the record itself. So a new article is a new record, that goes again if the user does not want it
PROCEDURE Article(new)
LOCAL was := RECNO()
DO Title WITH IIF(new, "New article", "Article " + TRIM(code))
IF new
   APPEND BLANK
   REPLACE taxed WITH .T., unit WITH "each"
ENDIF
@ 4, 6 SAY "Code           " GET code PICTURE "@!" VALID CodeOk(RECNO())
@ 6, 6 SAY "Description    " GET descr
@ 7, 6 SAY "Sold per       " GET unit PICTURE "@K"
@ 7, 32 SAY "each, box, hour, metre ..."
@ 9, 6 SAY "Price          " GET price RANGE 0,
@ 10, 6 SAY "What it costs  " GET cost RANGE 0,
@ 11, 6 SAY "With tax (Y/N) " GET taxed PICTURE "Y"
@ 13, 6 SAY "In stock       " GET stock
@ 14, 6 SAY "Order below    " GET minimum RANGE 0,
@ 14, 36 SAY "0: no stock is kept, as for hours of work"
@ 15, 6 SAY "Supplier       " GET supplier
DO Tell WITH "RETURN: next field.  SHIFT + RETURN: ready.  RUN/STOP: leave"
READ
* Without a code, or a new one that the user does not want: take it out
IF EMPTY(code) .OR. (new .AND. LASTKEY() = 27 .AND. (.NOT. CodeOk(RECNO()) .OR. Ask("Keep this article (Y/N)?", "YN") <> "Y"))
   DELETE                                       && forget it
   PACK
   IF LASTREC() > 0
      GO MIN(was, LASTREC())
   ENDIF
ENDIF
DO Save WITH "artcode"
RETURN

* Every code once. (It looks in the file itself: the article on the screen isn't in the index yet)
FUNCTION CodeOk(me)
LOCAL c := UPPER(code), there
IF EMPTY(c)
   RETURN .T.
ENDIF
* The same table once more, in another work area and with another name, so that the record on the screen stays where it is
SELECT 2
USE article ALIAS other INDEX artcode
SEEK TRIM(c)
there = .F.
DO WHILE .NOT. EOF() .AND. UPPER(code) = TRIM(c)
   there = there .OR. (UPPER(code) == c .AND. RECNO() <> me)
   SKIP
ENDDO
USE
SELECT 1
IF there
   DO Warn WITH "There is an article with this code already."
   DO Tell WITH "RETURN: next field.  SHIFT + RETURN: ready.  RUN/STOP: leave"
ENDIF
RETURN .NOT. there

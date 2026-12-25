* A new article
PROCEDURE NewArt
LOCAL c := SPACE(6), n := SPACE(24), s := 0, m := 0, p := 0.00
DO Title WITH "NEW ARTICLE"
@ 6, 10 SAY "Code   " GET c PICTURE "@!" VALID IsNew(c)
@ 8, 10 SAY "Name   " GET n VALID .NOT. EMPTY(n)
@ 10, 10 SAY "Stock  " GET s PICTURE "99999" RANGE 0,
@ 12, 10 SAY "Minimum" GET m PICTURE "99999" RANGE 0,
@ 14, 10 SAY "Price  " GET p PICTURE "9,999.99" RANGE 0.01,
READ
IF LASTKEY() = 27                       && RUN/STOP: forget it
   RETURN
ENDIF
APPEND BLANK
REPLACE code WITH c, name WITH n, stock WITH s, minimum WITH m, price WITH p
COMMIT
RETURN

* .T. if no article has this code yet
FUNCTION IsNew(c)
LOCAL found
IF EMPTY(c)
   RETURN .F.
ENDIF
LOCATE FOR code = c
found = FOUND()
@ 20, 10 SAY IIF(found, "There is an article with this code.", SPACE(40))
RETURN .NOT. found

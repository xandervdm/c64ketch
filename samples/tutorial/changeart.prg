* Find an article by the first letters of its name, and change it
PROCEDURE ChangeArt
LOCAL n := SPACE(24)
DO Title WITH "CHANGE AN ARTICLE"
@ 5, 10 SAY "Name, or its first letters:" GET n
READ
IF EMPTY(n) .OR. LASTKEY() = 27
   RETURN
ENDIF
SEEK UPPER(TRIM(n))
IF .NOT. FOUND()
   @ 7, 10 SAY "Not found. "
   WAIT "Press a key"
   RETURN
ENDIF
@ 7, 10 SAY "Code     " + code
@ 9, 10 SAY "Name    " GET name VALID .NOT. EMPTY(name)
@ 11, 10 SAY "Stock   " GET stock PICTURE "99999" RANGE 0,
@ 13, 10 SAY "Minimum " GET minimum PICTURE "99999" RANGE 0,
@ 15, 10 SAY "Price   " GET price PICTURE "9,999.99" RANGE 0.01,
@ 17, 10 SAY "Ordered " GET ordered
READ
COMMIT
RETURN

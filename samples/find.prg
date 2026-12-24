* The first letters are enough
PROCEDURE Find
PRIVATE name
name = SPACE(16)
CLEAR
@ 2, 14 SAY "Name, or its first letters:" GET name
READ
IF EMPTY(name) .OR. LASTKEY() = 27
   RETURN
ENDIF
SEEK UPPER(TRIM(name))
IF .NOT. FOUND()
   @ 4, 14 SAY "Not found."
   @ 6, 14 SAY ""
   WAIT
   RETURN
ENDIF
@ 4, 14 SAY "Name     " GET lastname
@ 5, 14 SAY "First    " GET firstname
@ 6, 14 SAY "Company  " GET company
@ 7, 14 SAY "City     " GET city
@ 8, 14 SAY "Phone    " GET phone
@ 9, 14 SAY "Balance  " GET balance PICTURE "999,999.99"
@ 11, 14 SAY "RETURN goes through the fields, RUN/STOP leaves."
READ
COMMIT
RETURN

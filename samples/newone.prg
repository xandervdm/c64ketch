PROCEDURE NewOne
PRIVATE name, town, owes, date
name = SPACE(16)
town = SPACE(14)
owes = 0.00
date = CTOD("24/12/2026")
CLEAR
@ 2, 10 TO 12, 69
@ 2, 14 SAY " NEW CUSTOMER "
@ 4, 14 SAY "Last name" GET name VALID Known(name)
@ 6, 14 SAY "City     " GET town
@ 8, 14 SAY "Balance  " GET owes PICTURE "999,999.99" RANGE 0,
@ 10, 14 SAY "Since    " GET date
READ
IF LASTKEY() <> 27
   APPEND BLANK
   REPLACE lastname WITH name, city WITH town, balance WITH owes, since WITH date, ;
           active WITH .T.
   COMMIT
ENDIF
RETURN

* A name must be there, and must not be in the file already
FUNCTION Known
PARAMETERS new
IF EMPTY(new)
   @ 14, 14 SAY "Please type a name.                    "
   RETURN .F.
ENDIF
SEEK UPPER(new)
@ 14, 14 SAY IIF(FOUND(), "This customer is in the file already.", SPACE(40))
RETURN .NOT. FOUND()

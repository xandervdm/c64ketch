* A new customer
PROCEDURE NewOne
LOCAL name := SPACE(16), first := SPACE(12), firm := SPACE(24), town := SPACE(14), land := SPACE(12)
LOCAL tel := SPACE(14), owes := 0.00, date := today
DO Title WITH "NEW CUSTOMER"
@ 5, 14 SAY "Last name" GET name VALID Known(name)
@ 7, 14 SAY "First    " GET first
@ 9, 14 SAY "Company  " GET firm
@ 11, 14 SAY "City     " GET town
@ 13, 14 SAY "Country  " GET land
@ 15, 14 SAY "Phone    " GET tel
@ 17, 14 SAY "Balance  " GET owes PICTURE "999,999.99" RANGE 0,
@ 19, 14 SAY "Since    " GET date RANGE , today
READ
IF LASTKEY() <> 27
   APPEND BLANK
   REPLACE lastname WITH name, firstname WITH first, company WITH firm, city WITH town, country WITH land, ;
           phone WITH tel, balance WITH owes, since WITH date, active WITH .T.
   COMMIT
ENDIF
RETURN

* A name must be there, and must not be in the file already
FUNCTION Known(new)
IF EMPTY(new)
   @ 21, 14 SAY "Please type a name.                    "
   RETURN .F.
ENDIF
SEEK UPPER(new)
@ 21, 14 SAY IIF(FOUND(), "This customer is in the file already.", SPACE(40))
RETURN .NOT. FOUND()

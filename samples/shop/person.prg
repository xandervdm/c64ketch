* One customer on the screen: a new one, or the current one
PROCEDURE Person(new)
LOCAL no := 1, y := 4, was
DO Title WITH IIF(new, "New customer", "Customer: " + TRIM(name))
IF new
   was = MAX(MIN(RECNO(), LASTREC()), 1)
   IF LASTREC() > 0
      GO LASTREC()                              && the last one in the file has the highest number
      no = number + 1
   ENDIF
   APPEND BLANK
   REPLACE number WITH no, since WITH DATE()
ENDIF
@ y, 6 SAY "Number      " + LTRIM(STR(number))
@ y + 2, 6 SAY "Name        " GET name
@ y + 3, 6 SAY "Contact     " GET contact
@ y + 4, 6 SAY "Street      " GET street
@ y + 5, 6 SAY "Town        " GET town
@ y + 6, 6 SAY "Phone       " GET phone
@ y + 7, 6 SAY "Note        " GET note
@ y + 9, 6 SAY "Days to pay " GET days RANGE 0, 365
@ y + 9, 26 SAY "0: as in the settings"
@ y + 11, 6 SAY "Customer since " + DTOC(since) + IIF(EMPTY(last), "", ",  last invoice " + DTOC(last))
IF owes <> 0
   SET COLOR TO R+/B
   @ y + 12, 6 SAY "Owes           " + LTRIM(TRANSFORM(owes, "9,999,999.99"))
   SET COLOR TO W+/B
ENDIF
DO Tell WITH "RETURN: next field.  SHIFT + RETURN: ready.  RUN/STOP: leave"
* The GETs are fields of the record itself: what is typed is in the table at once, and on the disk after Save
READ
IF EMPTY(name) .OR. (new .AND. LASTKEY() = 27 .AND. Ask("Keep this customer (Y/N)?", "YN") <> "Y")
   IF new
      DELETE                                    && forget it
      PACK
      IF LASTREC() > 0
         GO MIN(was, LASTREC())
      ENDIF
   ELSE
      REPLACE name WITH "?"
   ENDIF
ENDIF
DO Save WITH "custname"
RETURN

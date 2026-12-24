* A small customer file. It needs customer.dbf, and makes the index custname.64x.
PUBLIC count
choice = 1
USE customer
INDEX ON UPPER(lastname) TO custname
DO WHILE .T.
   CLEAR
   @ 1, 20 TO 12, 59 DOUBLE
   @ 2, 33 SAY "CUSTOMER FILE"
   @ 4, 30 PROMPT "New customer"
   @ 5, 30 PROMPT "Find a customer"
   @ 6, 30 PROMPT "Browse"
   @ 7, 30 PROMPT "Total balance"
   @ 8, 30 PROMPT "Leave"
   @ 10, 26 SAY LTRIM(STR(LASTREC())) + " customers in the file"
   MENU TO choice
   DO CASE
   CASE choice = 1
      DO NewOne
   CASE choice = 2
      DO Find
   CASE choice = 3
      DO Browse
   CASE choice = 4
      DO Total
   OTHERWISE
      EXIT
   ENDCASE
ENDDO
CLOSE DATABASES
CLEAR
? "Goodbye."
RETURN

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

PROCEDURE Browse
CLEAR
GO TOP
DO WHILE .NOT. EOF()
   IF ROW() > 21
      ?
      WAIT "A key for more ..."
      CLEAR
   ENDIF
   ? STR(RECNO(), 4), lastname, city, balance, since
   SKIP
ENDDO
?
WAIT
RETURN

PROCEDURE Total
PRIVATE sum, mean, start
CLEAR
start = SECONDS()
SET ORDER TO 0                    && as they are in the file: faster for a big table
COUNT TO count
SUM balance TO sum
AVERAGE balance TO mean FOR balance > 0
SET ORDER TO 1                    && by name again
@ 5, 20 SAY "Customers  " + STR(count, 12)
@ 6, 20 SAY "Total      " + TRANSFORM(sum, "9,999,999.99")
@ 7, 20 SAY "Average    " + TRANSFORM(mean, "9,999,999.99") + "  (without those that owe nothing)"
@ 9, 20 SAY "It took    " + STR(SECONDS() - start, 12, 2) + " seconds"
@ 11, 20 SAY ""
WAIT
RETURN

* The customers of the shop. Their number is one more than that of the last one in the file, so the file is always in the
* order of the numbers: a program can find a number without an index (see FindNo in the invoices)
* It shows: DBEDIT() with columns, pictures and headings of our own, and a function for the keys
PARAMETERS shop
SET PROCEDURE TO common
SET PROCEDURE TO changes
DO Start WITH "Customers", IIF(PCOUNT() > 0, shop, "")
PUBLIC _again
USE customer
DO Order WITH "custname", "name"
DECLARE _c[5], _h[5], _p[5]
_c[1] = "number"
_c[2] = "name"
_c[3] = "town"
_c[4] = "phone"
_c[5] = "owes"
_p[2] = REPLICATE("X", 22)                     && so that all of them fit in 80 characters
_p[3] = REPLICATE("X", 16)
_p[4] = REPLICATE("X", 14)
STORE "" TO _p[1], _p[5]
_h[1] = "No"
_h[2] = "Name"
_h[3] = "Town"
_h[4] = "Phone"
_h[5] = "Owes"
IF LASTREC() = 0
   DO Person WITH .T.
ENDIF
_again = .T.
DO WHILE _again
   DO Title WITH ""
   DO PeopleHelp
   _again = .F.
   DBEDIT(2, 0, 21, 79, _c, "PeopleKey", _p, _h)
ENDDO
USE
RUN shop WITH "1" + _shop

* The keys, at the bottom
PROCEDURE PeopleHelp
DO Keys WITH "RETURN: look or change   (N)ew   (F)ind by name   (O)wing only   (D)elete", "+ and - for a page, HOME, CLR   RUN/STOP: leave"
RETURN

* A key in the list
FUNCTION PeopleKey(what, col)
LOCAL k := LASTKEY(), s
IF what < 4
   RETURN 1
ENDIF
IF k = 27
   RETURN 0
ENDIF
k = IIF(k = 13, "R", UPPER(CHR(k)))
DO CASE
CASE k = "N" .OR. (k = "R" .AND. LASTREC() > 0 .AND. .NOT. EOF())
   DO Person WITH k = "N"
   _again = .T.
   RETURN 0
CASE k = "F"
   s = UPPER(Line("The name, or its first letters:", 20))
   IF .NOT. EMPTY(s)
      SET SOFTSEEK ON                           && if there is no such name: the next one
      SEEK s
      SET SOFTSEEK OFF
      IF EOF()
         GO BOTTOM
      ENDIF
   ENDIF
CASE k = "O"
   IF Ask("Only those who owe money (Y/N)?", "YN") = "Y"
      SET FILTER TO owes > 0
   ELSE
      SET FILTER TO
   ENDIF
   GO TOP
   DO PeopleHelp
   RETURN 2
CASE k = "D" .AND. .NOT. EOF()
   IF .NOT. EMPTY(last)
      DO Warn WITH "There are invoices for this customer."
   ELSEIF Ask("Delete " + TRIM(name) + " for good (Y/N)?", "YN") = "Y"
      DELETE
      PACK
      GO TOP
      DO PeopleHelp
      RETURN 2
   ENDIF
OTHERWISE
   RETURN 1
ENDCASE
DO PeopleHelp
RETURN 1

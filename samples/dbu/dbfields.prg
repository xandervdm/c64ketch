* Make a table (name is empty), or change the fields of one. The fields are records of a small table, DBUTEMP
* It shows: a table as a list to work on. COPY STRUCTURE EXTENDED writes the fields of a table as records, and CREATE ... FROM makes a table of such records
PROCEDURE DbFields(name)
LOCAL c[4], h[4], ok := .F.
DO FdErase WITH "dbutemp.dbf"
SELECT 1
IF .NOT. EMPTY(name)
   DO FdErase WITH "dbulist.dbf"
   USE (name)
   COPY STRUCTURE EXTENDED TO dbulist
ENDIF
CREATE TABLE dbutemp (field_name C(10), field_type C(1), field_len N(3), field_dec N(3), was C(10))
IF EMPTY(name)
   APPEND BLANK
   REPLACE field_type WITH "C", field_len WITH 10
ELSE
   APPEND FROM dbulist
   REPLACE ALL was WITH field_name              && to know later which one got another name
   ERASE dbulist.dbf
ENDIF
GO TOP
c[1] = "field_name"
c[2] = "field_type"
c[3] = "field_len"
c[4] = "field_dec"
h[1] = "Name"
h[2] = "Type"
h[3] = "Length"
h[4] = "Decimals"
DO WHILE .NOT. ok
   CLEAR
   @ 0, 1 SAY IIF(EMPTY(name), "A NEW TABLE", "THE FIELDS OF " + name)
   @ 3, 45 SAY "C  text, up to 254 long"
   @ 4, 45 SAY "N  number, up to 10 long"
   @ 5, 45 SAY "D  date"
   @ 6, 45 SAY "L  yes or no"
   @ 8, 45 SAY "The length has the point in it"
   DO FdHelp
   DBEDIT(2, 0, 21, 40, c, "FdKey", "", h)
   IF LASTKEY() = 27                            && (FdKey gives 0 for RUN/STOP and for Save)
      IF Ask("Leave without saving (Y/N)?", "YN") = "Y"
         EXIT
      ENDIF
   ELSE
      ok = FdGood()
   ENDIF
ENDDO
* All right: make the new table, or give the old one its new fields
IF ok
   IF EMPTY(name)
      name = NewName("Name of the new table:", "", ".DBF")
      IF .NOT. EMPTY(name)
         CREATE (name) FROM dbutemp
         _tab = name
      ENDIF
   ELSE
      DO FdSave WITH name
   ENDIF
ENDIF
USE
ERASE dbutemp.dbf
RETURN

* ERASE a file, if it is there
PROCEDURE FdErase(file)
IF FILE(file)
   ERASE (file)
ENDIF
RETURN

* The keys, at the bottom
PROCEDURE FdHelp
DO Tell WITH "RETURN: change   (A)dd a field   (I)nsert one   (D)elete this one"
@ 24, 1 SAY "(S)ave   RUN/STOP: leave without saving"
RETURN

* A key in the list of fields
FUNCTION FdKey(what, col)
LOCAL k := UPPER(CHR(LASTKEY())), r := ROW(), c := COL(), n, i
IF what < 4
   RETURN 1
ENDIF
DO CASE
CASE LASTKEY() = 27
   RETURN 0
CASE LASTKEY() = 13
   IF col = 1
      @ r, c GET field_name PICTURE "@!"
   ELSEIF col = 2
      k = Ask("The type: (C), (N), (D) or (L)?", "CNDL")
      DO FdHelp
      IF k = " "
         RETURN 1
      ENDIF
      REPLACE field_type WITH k
   ELSEIF col = 3
      @ r, c GET field_len PICTURE "999"
   ELSE
      @ r, c GET field_dec PICTURE "9"
   ENDIF
   READ
   * Some kinds have only one length
   IF field_type = "D"
      REPLACE field_len WITH 8, field_dec WITH 0
   ELSEIF field_type = "L"
      REPLACE field_len WITH 1, field_dec WITH 0
   ELSEIF field_type = "C"
      REPLACE field_dec WITH 0
   ENDIF
   IF (LASTKEY() = 13 .OR. col = 2) .AND. col < IIF(field_type = "N", 4, IIF(field_type = "C", 3, 2))
      KEYBOARD CHR(4) + CHR(13)                 && on to the next column
   ENDIF
* A new field at the end, or here
CASE k $ "AI"
   IF LASTREC() = 32
      Ask("A table has at most 32 fields. Press RETURN.", CHR(13))
      DO FdHelp
      RETURN 2
   ENDIF
   n = RECNO()
   APPEND BLANK
   REPLACE field_type WITH "C", field_len WITH 10
   IF k = "I"
      FOR i = LASTREC() TO n + 1 STEP -1         && the fields from here on one place down
         DO FdMove WITH i - 1, i
      NEXT
      GO n
      REPLACE field_name WITH "", field_type WITH "C", field_len WITH 10, field_dec WITH 0, was WITH ""
   ENDIF
   KEYBOARD REPLICATE(CHR(19), col - 1) + CHR(13)       && to the name, and change that
   RETURN 2
CASE k = "D" .AND. LASTREC() > 1
   n = RECNO()
   DELETE
   PACK
   GO MIN(n, LASTREC())
   RETURN 2
CASE k = "S"
   RETURN 0
ENDCASE
RETURN 1

* What is in record from goes to record to
PROCEDURE FdMove(from, to)
LOCAL a, b, c, d, e
GO from
a = field_name
b = field_type
c = field_len
d = field_dec
e = was
GO to
REPLACE field_name WITH a, field_type WITH b, field_len WITH c, field_dec WITH d, was WITH e
RETURN

* Look at any table, and change it. This program doesn't know the names of the fields: FCOUNT(), FIELD() and macros (&f)
* find out.
LOCAL file := SPACE(12), key, rec
DO WHILE .T.
   CLEAR
   @ 0, 0 TO 2, 79
   @ 1, 3 SAY "LOOK AT A TABLE"
   @ 5, 4 SAY "Which table (empty: stop)?" GET file PICTURE "@!"
   READ
   IF EMPTY(file) .OR. LASTKEY() = 27
      EXIT
   ENDIF
   IF .NOT. FILE(TRIM(file) + ".dbf")
      @ 7, 4 SAY "It is not on this disk. "
      WAIT "Press a key"
      LOOP
   ENDIF
   USE (TRIM(file))
   DO WHILE .T.
      DO ShowRec
      @ 23, 2 SAY "Next  Previous  Change  Delete or recall  Go to  Leave"
      key = UPPER(CHR(INKEY(0)))
      DO CASE
      CASE key = "N"
         SKIP
         IF EOF()
            GO BOTTOM
         ENDIF
      CASE key = "P"
         SKIP -1
      CASE key = "C"
         DO ChangeRec
      CASE key = "D"
         IF DELETED()
            RECALL
         ELSE
            DELETE
         ENDIF
      CASE key = "G"
         rec = RECNO()
         @ 23, 0 CLEAR
         @ 23, 2 SAY "Record number:" GET rec PICTURE "99999" RANGE 1, LASTREC()
         READ
         GO rec
      CASE key = "L" .OR. LASTKEY() = 27
         EXIT
      ENDCASE
   ENDDO
   USE
ENDDO
CLEAR
RETURN

* The first 20 fields, each on its own line
PROCEDURE ShowRec
LOCAL i, f
@ 2, 0 CLEAR
@ 1, 40 SAY "record " + LTRIM(STR(RECNO())) + " of " + LTRIM(STR(LASTREC())) + IIF(DELETED(), "  DELETED", SPACE(9))
FOR i = 1 TO MIN(FCOUNT(), 20)
   f = FIELD(i)
   @ i + 1, 2 SAY f
   @ i + 1, 14 SAY &f
NEXT
RETURN

PROCEDURE ChangeRec
LOCAL i, f
FOR i = 1 TO MIN(FCOUNT(), 20)
   f = FIELD(i)
   @ i + 1, 13 SAY "" GET &f
NEXT
READ
COMMIT
RETURN

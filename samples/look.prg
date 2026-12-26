* Look at any table, and change it. This program doesn't know the names of the fields: FCOUNT(), FIELD() and macros (&f)
* find out.
PARAMETERS back                         && the program that started this one, if there is one: see menu.prg
LOCAL names[41], n, choice := 1, key, rec
n = ADIR("*.DBF", names)
IF n = 0
   ? "There is no table on this disk."
   QUIT
ENDIF
ASORT(names, 1, MIN(n, 40))
DO WHILE .T.
   CLEAR
   @ 0, 0 TO 2, 79
   @ 1, 3 SAY "LOOK AT A TABLE"
   @ 4, 4 SAY "Which table? Cursor keys and RETURN; RUN/STOP to leave"
   @ 5, 4 TO 6 + MIN(n, 16), 23
   choice = ACHOICE(6, 5, 5 + MIN(n, 16), 22, names, .T., "", MAX(choice, 1))
   IF choice = 0
      EXIT
   ENDIF
   USE (names[choice])
   DO WHILE .T.
      DO ShowRec
      @ 23, 4 SAY "Next  Previous  Browse  Change  Delete or recall  Go to  Leave"
      key = UPPER(CHR(INKEY(0)))
      DO CASE
      CASE key = "N"
         SKIP
         IF EOF()
            GO BOTTOM
         ENDIF
      CASE key = "P"
         SKIP -1
      CASE key = "B"
         @ 1, 40 SAY SPACE(38)
         @ 23, 0 CLEAR
         @ 23, 4 SAY "Cursor keys, + and - for a page, HOME and CLR; RETURN: this record"
         DBEDIT(3, 0, 22, 79)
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
         @ 23, 4 SAY "Record number:" GET rec PICTURE "99999" RANGE 1, LASTREC()
         READ
         GO rec
      CASE key = "L" .OR. LASTKEY() = 27
         EXIT
      ENDCASE
   ENDDO
   USE
ENDDO
CLEAR
IF PCOUNT() > 0
   RUN (back)
ENDIF
RETURN

* The first 18 fields, each on its own line
PROCEDURE ShowRec
LOCAL i, f
@ 1, 40 SAY "record " + LTRIM(STR(RECNO())) + " of " + LTRIM(STR(LASTREC())) + IIF(DELETED(), "  DELETED", SPACE(12))
@ 3, 0 CLEAR
FOR i = 1 TO MIN(FCOUNT(), 18)
   f = FIELD(i)
   @ i + 3, 4 SAY f
   DO CASE
   CASE TYPE(f) = "N"
      @ i + 3, 18 SAY LTRIM(STR(&f))
   CASE TYPE(f) = "L"
      @ i + 3, 18 SAY IIF(&f, "Yes", "No")
   OTHERWISE
      @ i + 3, 18 SAY &f
   ENDCASE
NEXT
RETURN

PROCEDURE ChangeRec
LOCAL i, f
@ 3, 18 CLEAR TO 22, 79
FOR i = 1 TO MIN(FCOUNT(), 18)
   f = FIELD(i)
   @ i + 3, 18 GET &f
NEXT
@ 23, 0 CLEAR
@ 23, 4 SAY "RETURN: next field.  SHIFT + RETURN: ready.  RUN/STOP: stop"
READ
COMMIT
RETURN

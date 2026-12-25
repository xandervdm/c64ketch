* Look at any table, and change it. This program doesn't know the names of the fields: FCOUNT(), FIELD() and macros (&f)
* find out.
LOCAL names[40], n, choice := 1, file, key, rec
n = ADIR("*.DBF", names)
IF n = 0
   ? "There is no table on this disk."
   QUIT
ENDIF
n = MIN(n, LEN(names))
ASORT(names, 1, n)
DO WHILE .T.
   CLEAR
   @ 0, 0 TO 2, 79
   @ 1, 3 SAY "LOOK AT A TABLE"
   file = Choose(names, n, @choice)
   IF EMPTY(file)
      EXIT
   ENDIF
   USE (file)
   DO WHILE .T.
      DO ShowRec
      @ 23, 4 SAY "Next  Previous  Change  Delete or recall  Go to  Leave"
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
RETURN

* Which table? With up to 16 of them, choose with the cursor keys and RETURN; else type a name. Empty: none
FUNCTION Choose(names, n, choice)
LOCAL file := SPACE(16), i
IF n <= 16
   @ 4, 4 SAY "Which table? Cursor keys and RETURN; RUN/STOP to leave"
   FOR i = 1 TO n
      @ 5 + i, 6 PROMPT " " + PadTo(names[i], 17)
   NEXT
   MENU TO choice
   RETURN IIF(choice = 0, "", names[MAX(choice, 1)])
ENDIF
FOR i = 1 TO n
   @ 8 + INT((i - 1) / 4), 4 + (i - 1) % 4 * 18 SAY names[i]
NEXT
DO WHILE .T.
   @ 4, 4 SAY "Which table (empty: leave)?" GET file PICTURE "@!"
   READ
   IF EMPTY(file) .OR. LASTKEY() = 27
      RETURN ""
   ENDIF
   IF .NOT. "." $ file                  && ORDERS is as good as ORDERS.DBF
      file = PadTo(TRIM(file) + ".DBF", 16)
   ENDIF
   IF ASCAN(names, TRIM(file), 1, n) > 0
      RETURN TRIM(file)
   ENDIF
   @ 6, 4 SAY "It is not on this disk."
ENDDO
RETURN ""

FUNCTION PadTo(text, width)
RETURN LEFT(text + SPACE(width), width)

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

* The records of table _tab as a list. All keys that do not move come to DbKey
* DBEDIT() draws the list and moves the bar; it calls our function DbKey for all other keys. That gives 0: stop, 1: go on, 2: draw again
PROCEDURE DbBrowse
SELECT 1
CLEAR
USE (_tab)
STORE "" TO _ix, _only, _sf
DO WHILE .T.
   DO DbScreen
   _more = .F.
   DBEDIT(2, 0, 21, 79, "", "DbKey")
   IF .NOT. _more
      EXIT
   ENDIF
   DO DbMore                                    && now: the list needs a lot of memory
ENDDO
USE
SET FILTER TO
RETURN

* What is around the list
PROCEDURE DbScreen
CLEAR
@ 0, 1 SAY _tab
IF .NOT. EMPTY(_ix)
   @ 0, 48 SAY "index " + _ix
ENDIF
@ 1, 1 SAY IIF(EMPTY(_only), "", "only " + _only)
DO DbKeys
RETURN

* The keys, in the two lines at the bottom
PROCEDURE DbKeys
DO Tell WITH "RETURN: change  (E)dit  (A)dd  (D)elete or recall  (F)ind  (N)ext  (O)nly"
@ 24, 1 SAY "(G)o to  (I)ndex  (T)otal  (M)ore  RUN/STOP: leave  + - HOME CLR: move"
RETURN

* DBEDIT() calls this. What: 4 is a key, less: it is waiting
FUNCTION DbKey(what, col)
LOCAL f := FIELD(col), k := LASTKEY(), r := ROW(), c := COL(), n
IF what < 4
   @ 0, 16 SAY "record " + LTRIM(STR(IIF(EOF(), 0, RECNO()))) + " of " + LTRIM(STR(LASTREC())) + IIF(DELETED(), "  DELETED     ", SPACE(16))
   RETURN 1
ENDIF
IF k = 27                                       && RUN/STOP: leave the list
   RETURN 0
ENDIF
* From here on k is a letter: R for RETURN, else what was typed
k = IIF(k = 13, "R", IIF(k > 32 .AND. k < 128, UPPER(CHR(k)), " "))
IF EOF() .AND. k $ "REDTNG"                     && nothing to work on
   RETURN 1
ENDIF
DO CASE
* Change one field, in its place in the list. A long text scrolls in the room that there is (@S)
CASE k = "R"
   IF TYPE(f) = "C"
      @ r, c GET &f PICTURE "@S" + LTRIM(STR(MIN(80 - c, LEN(&f))))
   ELSE
      @ r, c GET &f
   ENDIF
   READ
   RETURN IIF(EMPTY(_ix), 1, 2)                 && with an index the record may have moved
CASE k = "D"
   IF DELETED()
      RECALL
   ELSE
      DELETE
   ENDIF
   RETURN 1
CASE k = "E" .OR. k = "A"
   IF k = "A"
      APPEND BLANK
   ENDIF
   DO DbRecord
CASE k = "F"
   DO DbFind WITH f, .T.
   DO DbKeys
   RETURN 1
CASE k = "N"
   DO DbFind WITH f, .F.
   DO DbKeys
   RETURN 1
CASE k = "G"
   n = VAL(GetLine("Go to record:", "", 5))
   IF n > 0 .AND. n <= LASTREC()
      GO n
   ENDIF
   DO DbKeys
   RETURN 1
CASE k = "O"
   DO DbOnly WITH f
CASE k = "I"
   DO DbIndex WITH f
CASE k = "T"
   DO DbTotal WITH f
   DO DbKeys
   RETURN 1
* DbMore can only run after DBEDIT() has ended: see above
CASE k = "M"
   _more = .T.
   RETURN 0
OTHERWISE
   RETURN 1
ENDCASE
DO DbScreen
RETURN 2

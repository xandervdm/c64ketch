* DBU: look at any table, change it, make a new one, or change its fields.
* Another program can start it, and tell where to go back to and which table to open: RUN dbu WITH "menu;CUSTOMER"
* This part is always in memory; the rest is in files of their own. All variables that live longer than one procedure
* begin with _, so that no field of a table can hide them. The others are LOCAL: nothing can hide those.
* It shows: how to write one program for tables that it does not know, with FIELD(), TYPE() and macros (&f)
PARAMETERS given
LOCAL choice := 1
PUBLIC _more, _tab, _back, _ix, _only, _sf, _sv, _ff, _fv
STORE "" TO _tab, _back
IF PCOUNT() > 0
   _back = Part(given, 1)
   _tab = UPPER(Part(given, 2))
   IF .NOT. EMPTY(_tab) .AND. FILE(_tab + ".DBF")
      DO DbBrowse
   ENDIF
ENDIF
DO WHILE choice > 0
   CLEAR
   @ 0, 0 TO 2, 79
   @ 1, 3 SAY "DBU"
   @ 1, 56 SAY "for the tables on disk"
   @ 5, 28 TO 14, 51
   @ 6, 30 PROMPT "(O)pen a table      "
   @ 7, 30 PROMPT "(N)ew table         "
   @ 8, 30 PROMPT "(F)ields of a table "
   @ 9, 30 PROMPT "(C)opy a file       "
   @ 10, 30 PROMPT "(R)ename a file     "
   @ 11, 30 PROMPT "(E)rase a file      "
   @ 13, 30 PROMPT "(L)eave             "
   @ 23, 1 SAY "Press a letter in brackets, or RETURN"
   MENU TO choice
   DO CASE
   CASE choice = 1
      _tab = Pick("*.DBF", "Which table?")
      IF .NOT. EMPTY(_tab)
         _tab = LEFT(_tab, AT(".", _tab) - 1)
         DO DbBrowse
      ENDIF
   CASE choice = 2
      _tab = ""
      DO DbFields WITH ""
      IF .NOT. EMPTY(_tab)
         DO DbBrowse
      ENDIF
   CASE choice = 3
      _tab = Pick("*.DBF", "Of which table?")
      IF .NOT. EMPTY(_tab)
         DO DbFields WITH LEFT(_tab, AT(".", _tab) - 1)
      ENDIF
   CASE choice = 7
      choice = 0
   CASE choice > 3
      DO DbFiles WITH (choice)
   ENDCASE
ENDDO
CLEAR
IF .NOT. EMPTY(_back)
   RUN (_back)
ENDIF

* Part n of a text with ; between the parts
FUNCTION Part(s, n)
LOCAL i
s = s + ";"
FOR i = 2 TO n
   s = SUBSTR(s, AT(";", s) + 1)
NEXT
RETURN LEFT(s, AT(";", s) - 1)

* A line of text at the bottom
PROCEDURE Tell(s)
@ 23, 0 CLEAR
@ 23, 1 SAY s
RETURN

* A question at the bottom, and one of these keys; RUN/STOP gives a blank
FUNCTION Ask(s, keys)
LOCAL k := 0
DO Tell WITH s
DO WHILE .NOT. UPPER(CHR(k)) $ keys
   k = INKEY(0)
   IF k = 27
      RETURN " "
   ENDIF
ENDDO
RETURN UPPER(CHR(k))

* Ask for a line of text at the bottom. RUN/STOP gives an empty text
FUNCTION Line(s, old, size)
LOCAL v := LEFT(old + SPACE(size), size)
DO Tell WITH s
@ 23, LEN(s) + 2 GET v PICTURE "@K!"
READ
RETURN IIF(LASTKEY() = 27, "", TRIM(LTRIM(v)))

* A new file with this ending: asks for the name, until there is no such file. Without the ending; empty: leave it
FUNCTION NewName(s, old, ending)
LOCAL v := old
DO WHILE .T.
   v = Line(s, v, 12)
   IF EMPTY(v) .OR. .NOT. FILE(v + ending)
      RETURN v
   ENDIF
   Ask(v + ending + " is there already. Press RETURN.", CHR(13))
ENDDO
RETURN ""

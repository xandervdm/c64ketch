* DBU: look at any table, change it, make a new one, or change its fields.
* Another program can start it, and tell where to go back to and which table to open: RUN dbu WITH "menu;CUSTOMER"
* This part is always in memory, so it is small; the rest is in files of their own. All variables that live longer than one procedure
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
   choice = DbMenu(choice)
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

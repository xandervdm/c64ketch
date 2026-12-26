* What is needed less often
PROCEDURE DbMore
LOCAL m[8], n, name, k
m[1] = "Copy these records"
m[2] = "Add from a table"
m[3] = "Print"
m[4] = "Pack: deleted out"
m[5] = "Empty the table"
m[6] = "Fields"
@ 6, 28 CLEAR TO 13, 50
@ 6, 28 TO 13, 50
DO Tell WITH "Cursor keys and RETURN, or a letter. RUN/STOP: nothing"
n = ACHOICE(7, 30, 12, 49, m)
DO CASE
CASE n = 1
   name = NewName("Name of the new table:", "", ".DBF")
   IF .NOT. EMPTY(name)
      DO Tell WITH "Copying ..."
      COPY TO (name)
   ENDIF
CASE n = 2
   name = Pick("*.DBF", "Add the records of which table?")
   IF name == _tab + ".DBF"
      Ask("That is this table. Press RETURN.", CHR(13))
   ELSEIF .NOT. EMPTY(name)
      DO Tell WITH "Adding ..."
      APPEND FROM (name)
   ENDIF
CASE n = 3
   DO DbPrint
CASE n = 4
   IF Ask("Take the deleted records out for good (Y/N)?", "YN") = "Y"
      DO Tell WITH "Packing ..."
      PACK
   ENDIF
CASE n = 5
   IF Ask("Take ALL records out for good (Y/N)?", "YN") = "Y"
      ZAP
   ENDIF
CASE n = 6
   USE
   DO DbFields WITH _tab
   USE (_tab)
   STORE "" TO _ix, _only, _sf
ENDCASE
RETURN

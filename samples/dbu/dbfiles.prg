* Copy (4), rename (5) or erase (6) a file
PROCEDURE DbFiles(what)
LOCAL old, new, ending := Ask("A Table, an Index, a Print file, or Other?", "TIPO")
IF ending = " "
   RETURN
ENDIF
old = Pick(IIF(ending = "T", "*.DBF", IIF(ending = "I", "*.64X", IIF(ending = "P", "*.TXT", "*"))), IIF(what = 4, "Copy", IIF(what = 5, "Rename", "Erase")) + " which file?")
IF EMPTY(old)
   RETURN
ENDIF
IF what = 6
   IF Ask("Erase " + old + " for good (Y/N)?", "YN") = "Y"
      ERASE (old)
   ENDIF
   RETURN
ENDIF
ending = IIF("." $ old, SUBSTR(old, RAT(".", old)), "")
new = NewName("New name, without " + ending + ":", "", ending)
IF .NOT. EMPTY(new)
   DO Tell WITH "Working ..."
   IF what = 4
      COPY FILE (old) TO (new + ending)
   ELSE
      RENAME (old) TO (new + ending)
   ENDIF
ENDIF
RETURN

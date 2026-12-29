* The order of the list: by field f, with an index that is there, or as in the file
PROCEDURE DbIndex(f)
LOCAL k := Ask("In the order of " + f + ": (M)ake an index, (O)pen one, or as in the (F)ile?", "MOF"), name
DO CASE
CASE k = "M"
   IF TYPE(f) = "L"
      Ask("There is no index for yes or no. Press RETURN.", CHR(13))
      RETURN
   ENDIF
   name = GetLine("Name of the index:", LEFT(f, 8), 12)
   IF EMPTY(name)
      RETURN
   ENDIF
   DO Tell WITH "Making the index ..."
   _ff = IIF(EMPTY(_only), f, _ff)
   IF TYPE(f) = "C"                             && a text needs UPPER()
      INDEX ON UPPER(&f) TO (name)
   ELSE
      INDEX ON &f TO (name)
   ENDIF
   _ix = f
CASE k = "O"
   name = Pick("*.64X", "Which index?")
   IF .NOT. EMPTY(name)
      SET INDEX TO (LEFT(name, AT(".", name) - 1))
      _ix = LEFT(name, AT(".", name) - 1)
   ENDIF
CASE k = "F"
   SET INDEX TO
   _ix = ""
OTHERWISE
   RETURN
ENDCASE
GO TOP
RETURN

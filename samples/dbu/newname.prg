* A new file with this ending: asks for the name, until there is no such file. Without the ending; empty: leave it
FUNCTION NewName(s, old, ending)
LOCAL v := old
DO WHILE .T.
   v = GetLine(s, v, 12)
   IF EMPTY(v) .OR. .NOT. FILE(v + ending)
      RETURN v
   ENDIF
   Ask(v + ending + " is there already. Press RETURN.", CHR(13))
ENDDO
RETURN ""

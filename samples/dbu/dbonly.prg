* Show only some of the records: a condition for field f
* The filter works on after this procedure has ended, so it can only use variables that stay: _ff and _fv, not a LOCAL
PROCEDURE DbOnly(f)
LOCAL k
IF .NOT. EMPTY(_only)                           && the second time: all records again
   SET FILTER TO
   _only = ""
   RETURN
ENDIF
k = Ask("Only: " + f + IIF(TYPE(f) = "C", " (C)ontains", "") + "  = is  < is less  > is more  or (D)eleted ones?", IIF(TYPE(f) = "C", "C=<>D", "=<>D"))
IF k = " "
   RETURN
ENDIF
IF k <> "D"
   _fv = DbValue(f, f + " " + IIF(k = "C", "contains", k))
   IF LASTKEY() = 27
      RETURN
   ENDIF
ENDIF
_ff = f
DO CASE
CASE k = "C"
   SET FILTER TO _fv $ UPPER(&_ff)
CASE k = "="
   IF TYPE(f) = "C"
      SET FILTER TO UPPER(&_ff) = _fv
   ELSE
      SET FILTER TO &_ff = _fv
   ENDIF
CASE k = "<"
   SET FILTER TO &_ff < _fv
CASE k = ">"
   SET FILTER TO &_ff > _fv
CASE k = "D"
   SET FILTER TO DELETED()
ENDCASE
DO Tell WITH "Looking ..."
GO TOP
IF EOF()                                        && the filter lets nothing through
   Ask("There are no such records. Press RETURN.", CHR(13))
   SET FILTER TO
   GO TOP
ELSE
   _only = IIF(k = "D", "deleted records", f + " " + IIF(k = "C", "contains", k) + " " + Show(_fv))
ENDIF
RETURN

* A value as text
FUNCTION Show(v)
DO CASE
CASE VALTYPE(v) = "N"
   RETURN LTRIM(STR(v))
CASE VALTYPE(v) = "D"
   RETURN DTOC(v)
CASE VALTYPE(v) = "L"
   RETURN IIF(v, "yes", "no")
ENDCASE
RETURN v

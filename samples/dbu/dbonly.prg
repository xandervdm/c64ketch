* Show only some of the records: a condition for field f, or one that the user writes, for any fields
* The filter works on after this procedure has ended, so it can only use variables that stay: _ff and _fv, not a LOCAL
PROCEDURE DbOnly(f)
LOCAL k
IF .NOT. EMPTY(_only)                           && the second time: all records again
   SET FILTER TO
   _only = ""
   RETURN
ENDIF
k = Ask("Only: " + f + IIF(TYPE(f) = "C", " (C)ontains", "") + "  = is  < less  > more  (D)eleted  (W)rite it yourself?", IIF(TYPE(f) = "C", "C=<>DW", "=<>DW"))
IF k = " "
   RETURN
ENDIF
IF k = "W"
   DO Tell WITH "Condition:"
   _fv = SPACE(80)
   @ 23, 12 GET _fv PICTURE "@S65"
   READ
   _fv = TRIM(_fv)
   IF LASTKEY() = 27 .OR. EMPTY(_fv)
      RETURN
   ENDIF
   DO Tell WITH "Looking ..."
   IF TYPE(_fv) <> "L"                          && TYPE() tries it: a condition gives .T. or .F.
      Ask("That is no condition. One is:  city = 'Lyon' .AND. balance > 100", CHR(13))
      RETURN
   ENDIF
ELSEIF k <> "D"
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
CASE k = "W"
   SET FILTER TO &_fv
ENDCASE
DO Tell WITH "Looking ..."
GO TOP
IF EOF()                                        && the filter lets nothing through
   Ask("There are no such records. Press RETURN.", CHR(13))
   SET FILTER TO
   GO TOP
ELSE
   _only = IIF(k = "D", "deleted records", IIF(k = "W", LEFT(_fv, 30), f + " " + IIF(k = "C", "contains", k) + " " + Show(_fv)))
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

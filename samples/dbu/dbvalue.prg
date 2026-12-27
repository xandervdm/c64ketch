* Ask for a value of the same kind as field f. RUN/STOP: then LASTKEY() is 27
FUNCTION DbValue(f, s)
LOCAL v
* An empty value of the right kind: GET then knows what can be typed
DO CASE
CASE TYPE(f) = "C"
   v = SPACE(MIN(LEN(&f), 40))
CASE TYPE(f) = "N"
   v = &f - &f                                  && 0, with as many decimals as the field
CASE TYPE(f) = "D"
   v = CTOD("")
OTHERWISE
   v = .T.
ENDCASE
DO Tell WITH s
@ 23, LEN(s) + 2 GET v
READ
RETURN IIF(TYPE(f) = "C", UPPER(TRIM(v)), v)

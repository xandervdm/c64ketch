* Ask for a value of the same kind as field f. RUN/STOP: then LASTKEY() is 27
FUNCTION DbValue(f, s)
LOCAL v
DO CASE
CASE TYPE(f) = "C"
   v = SPACE(MIN(LEN(&f), 40))
CASE TYPE(f) = "N"
   v = &f - &f
CASE TYPE(f) = "D"
   v = CTOD("")
OTHERWISE
   v = .T.
ENDCASE
DO Tell WITH s
@ 23, LEN(s) + 2 GET v
READ
RETURN IIF(TYPE(f) = "C", UPPER(TRIM(v)), v)

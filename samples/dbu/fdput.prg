* Put a value in field f, that can be of another kind
PROCEDURE FdPut(f, v)
DO CASE
CASE TYPE(f) == VALTYPE(v)
   REPLACE &f WITH v
CASE TYPE(f) = "C" .AND. VALTYPE(v) = "N"
   REPLACE &f WITH LTRIM(STR(v))
CASE TYPE(f) = "C" .AND. VALTYPE(v) = "D"
   REPLACE &f WITH DTOC(v)
CASE TYPE(f) = "N" .AND. VALTYPE(v) = "C"
   REPLACE &f WITH VAL(v)
CASE TYPE(f) = "D" .AND. VALTYPE(v) = "C"
   REPLACE &f WITH CTOD(v)
ENDCASE
RETURN

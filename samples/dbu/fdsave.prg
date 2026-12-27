* The table gets the fields of DBUTEMP. Its records go to a new table first; the old one is only erased when all is there
PROCEDURE FdSave(name)
* before and after: the fields that have got another name
LOCAL i, n := 0, before[32], after[32], v
GO TOP
DO WHILE .NOT. EOF()                            && fields with another name now
   IF .NOT. EMPTY(was) .AND. .NOT. was == field_name
      n = n + 1
      before[n] = TRIM(was)
      after[n] = TRIM(field_name)
   ENDIF
   SKIP
ENDDO
DO Tell WITH "Copying the records ..."
DO FdErase WITH "dbunew.dbf"
CREATE dbunew FROM dbutemp
APPEND FROM (name)                              && fields with the same name
IF n > 0
   DO Tell WITH "The fields with a new name ..."
   SELECT 2
   USE (name)
   SELECT 1
   DO WHILE .NOT. EOF()
      FOR i = 1 TO n
         SELECT 2
         v = before[i]
         v = &v                                 && v is a name; now it is the value of that field
         SELECT 1
         DO FdPut WITH after[i], v
      NEXT
      SELECT 2
      SKIP
      SELECT 1
      SKIP
   ENDDO
   SELECT 2
   USE
   SELECT 1
ENDIF
USE
* Only now the old table goes. If the power fails before this, nothing is lost
RENAME (name + ".DBF") TO dbuold.dbf
RENAME dbunew.dbf TO (name + ".DBF")
ERASE dbuold.dbf
RETURN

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

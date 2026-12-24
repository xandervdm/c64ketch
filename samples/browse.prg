PROCEDURE Browse
CLEAR
GO TOP
DO WHILE .NOT. EOF()
   IF ROW() > 21
      ?
      WAIT "A key for more ..."
      CLEAR
   ENDIF
   ? STR(RECNO(), 4), lastname, city, balance, since
   SKIP
ENDDO
?
WAIT
RETURN

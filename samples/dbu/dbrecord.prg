* All fields of a record, 18 on a page
PROCEDURE DbRecord
LOCAL i := 1, k, f, y
DO WHILE i <= FCOUNT()
   CLEAR
   @ 0, 1 SAY _tab + "   record " + LTRIM(STR(RECNO())) + IIF(DELETED(), "   DELETED", "")
   y = 2
   DO WHILE y < 20 .AND. i <= FCOUNT()
      f = FIELD(i)
      @ y, 1 SAY f
      * The place decides how much of a long text is seen; it scrolls while typing
      IF TYPE(f) = "C"
         @ y, 14 GET &f PICTURE "@S" + LTRIM(STR(MIN(65, LEN(&f))))
      ELSE
         @ y, 14 GET &f
      ENDIF
      y = y + 1
      i = i + 1
   ENDDO
   DO Tell WITH "RETURN: next field" + IIF(i > FCOUNT(), "", " and page") + ".  SHIFT + RETURN: ready.  RUN/STOP: leave"
   READ
   IF LASTKEY() = 27 .OR. LASTKEY() = 23        && RUN/STOP, or SHIFT + RETURN: not to the next page
      EXIT
   ENDIF
ENDDO
RETURN

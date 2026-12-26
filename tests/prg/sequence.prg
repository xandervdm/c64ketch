* DISK: customer.dbf=samples/customer.dbf:3
* BEGIN SEQUENCE: errors and BREAK
LOCAL i
PRIVATE x
x = "outside"
BEGIN SEQUENCE
   ? "one"
   USE nosuch
   ? "never"
RECOVER
   ? "caught", ERROR(), MESSAGE()
END SEQUENCE
? "on"
FOR i = 1 TO 3
   BEGIN SEQUENCE
      DO Deep WITH i, i
      ? "no error with", i, x
   RECOVER
      ? "error", ERROR(), MESSAGE(), i, x
   END
NEXT
* one inside another
BEGIN SEQUENCE
   BEGIN SEQUENCE
      ? 1 / 0
   RECOVER
      ? "inner:", MESSAGE()
      ? 1 + "a"
   END
   ? "never"
RECOVER
   ? "outer:", MESSAGE()
END
BEGIN SEQUENCE
   BREAK
END
? "behind END", ERROR()
? Try("5"), Try("x"), Try("7")
USE customer
BEGIN SEQUENCE
   SELECT 2
   USE customer ALIAS again
   ? again->nofield
RECOVER
   ? MESSAGE(), SELECT()
END
SELECT 1
? lastname
? "last", nosuchvar

PROCEDURE Deep(n, left)
PRIVATE x
x = "deep"
IF left > 0
   DO Deep WITH n, left - 1
ELSEIF n = 2
   BREAK
ELSEIF n = 3
   ? nosuchvar
ENDIF
RETURN

FUNCTION Try(s)
BEGIN SEQUENCE
   IF s = "x"
      ? VAL(s) + s
   ENDIF
   RETURN "good"
RECOVER
   RETURN "bad"
END
RETURN "?"

* How many records, and for a number the total, average, lowest and highest
PROCEDURE DbTotal(f)
LOCAL old := RECNO(), n := 0, s, lo, hi, v
DO Tell WITH "Counting ..."
GO TOP
* &f is the value of the field whose name is in f. SUM could give the total, but not the lowest and the highest
IF TYPE(f) = "N"
   s = 0
   lo = &f
   hi = lo
   DO WHILE .NOT. EOF()
      v = &f
      n = n + 1
      s = s + v
      lo = MIN(lo, v)
      hi = MAX(hi, v)
      SKIP
   ENDDO
   IF n > 0
      DO Tell WITH f + ": " + LTRIM(STR(n)) + " records, total " + LTRIM(STR(s)) + ", average " + LTRIM(STR(ROUND(s / n, 2)))
      @ 24, 1 SAY "from " + LTRIM(STR(lo)) + " to " + LTRIM(STR(hi)) + ".  Press a key"
   ENDIF
ELSE
   COUNT TO n
   DO Tell WITH LTRIM(STR(n)) + " records.  Press a key"
ENDIF
GO old
INKEY(0)
RETURN

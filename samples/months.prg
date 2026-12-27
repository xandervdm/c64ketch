* The orders of each month of this year, with bars. The orders are read once: every amount goes to the total of its month
PROCEDURE Months
LOCAL sum[12], m, most := 1, names := "JanFebMarAprMayJunJulAugSepOctNovDec"
DO Title WITH "ORDERS IN " + LTRIM(STR(YEAR(today)))
* An array has no values at first: give each element one
FOR m = 1 TO 12
   sum[m] = 0
NEXT
SELECT orders
GO TOP
DO WHILE .NOT. EOF()
   IF YEAR(day) = YEAR(today)
      m = MONTH(day)
      sum[m] = sum[m] + amount
   ENDIF
   SKIP
ENDDO
* The highest month decides how long the bars are
FOR m = 1 TO 12
   most = MAX(most, sum[m])
NEXT
FOR m = 1 TO 12                         && the best month gets 50 characters
   @ m + 4, 4 SAY SUBSTR(names, m * 3 - 2, 3) + Money(sum[m]) + "  " + REPLICATE("=", INT(sum[m] * 50 / most))
NEXT
@ 18, 4 SAY "The best month: " + LTRIM(Money(most))
Ask("Press RETURN.", CHR(13))
RETURN

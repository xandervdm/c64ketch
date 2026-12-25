* The orders of each month of this year, with bars
PROCEDURE Months
LOCAL m, sum, most := 1, names := "JanFebMarAprMayJunJulAugSepOctNovDec"
DO Title WITH "ORDERS IN " + LTRIM(STR(YEAR(today)))
SELECT orders
FOR m = 1 TO 12
   SUM amount TO sum FOR MONTH(day) = m .AND. YEAR(day) = YEAR(today)
   most = MAX(most, sum)
   @ m + 4, 4 SAY SUBSTR(names, m * 3 - 2, 3) + Money(sum) + "  " + REPLICATE("=", MIN(50, INT(sum / 40)))
NEXT
@ 18, 4 SAY "The best month: " + LTRIM(Money(most)) + ".  One = is 40."
Ask("Press RETURN.", CHR(13))
RETURN

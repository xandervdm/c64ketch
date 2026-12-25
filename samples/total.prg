* Totals of both tables
PROCEDURE Total
LOCAL count, sum, owing, start := SECONDS()
DO Title WITH "TOTALS"
SET ORDER TO 0                          && as they are in the file: faster for a big table
SUM 1, balance, IIF(balance > 0, 1, 0) TO count, sum, owing      && all in one go
SET ORDER TO 1                          && by name again
@ 5, 14 SAY "Customers  " + STR(count, 12)
@ 6, 14 SAY "Balance    " + Money(sum)
@ 7, 14 SAY "Average    " + Money(sum / MAX(owing, 1)) + "  (without those that owe nothing)"
SELECT orders
SUM 1, amount, IIF(paid, 0, amount) TO count, sum, owing
@ 9, 14 SAY "Orders     " + STR(count, 12)
@ 10, 14 SAY "Amount     " + Money(sum)
@ 11, 14 SAY "Still open " + Money(owing)
@ 13, 14 SAY "It took    " + STR(SECONDS() - start, 12, 2) + " seconds"
Ask("Press RETURN.", CHR(13))
RETURN

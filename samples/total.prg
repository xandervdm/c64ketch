PROCEDURE Total
PRIVATE sum, mean, start
CLEAR
start = SECONDS()
SET ORDER TO 0                    && as they are in the file: faster for a big table
COUNT TO count
SUM balance TO sum
AVERAGE balance TO mean FOR balance > 0
SET ORDER TO 1                    && by name again
@ 5, 20 SAY "Customers  " + STR(count, 12)
@ 6, 20 SAY "Total      " + TRANSFORM(sum, "9,999,999.99")
@ 7, 20 SAY "Average    " + TRANSFORM(mean, "9,999,999.99") + "  (without those that owe nothing)"
@ 9, 20 SAY "It took    " + STR(SECONDS() - start, 12, 2) + " seconds"
@ 11, 20 SAY ""
WAIT
RETURN

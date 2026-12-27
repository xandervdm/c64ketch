* What is below its minimum, for each supplier. The names are sorted in an array: an index would take minutes on a 1541
PROCEDURE ToBuy
* Each element is the supplier with the number of the record behind it. Sorted, all articles of a supplier are together
LOCAL a[60], n := 0, i, s, q, sum := 0.00, all := 0.00
IF .NOT. Report("What to order", "Code        Description                    Stock  Minimum    Order      Cost")
   RETURN
ENDIF
USE article
GO TOP
DO WHILE .NOT. EOF() .AND. n < 60
   IF stock < minimum
      n = n + 1
      a[n] = LEFT(supplier, 14) + STR(RECNO(), 5)
   ENDIF
   SKIP
ENDDO
IF n > 1
   ASORT(a, 1, n)
ENDIF
s = "?"
FOR i = 1 TO n
   IF _stop
      EXIT
   ENDIF
   GO VAL(RIGHT(a[i], 5))                       && the last 5 characters are the record
   * Another supplier: first the total of the one before
   IF .NOT. s == LEFT(a[i], 14)
      IF i > 1
         DO Out WITH SPACE(64) + Money(sum)
         DO Out WITH ""
      ENDIF
      sum = 0.00
      s = LEFT(a[i], 14)
      DO Out WITH IIF(EMPTY(supplier), "No supplier", TRIM(supplier)) + ":"
   ENDIF
   q = 2 * minimum - stock                      && twice the minimum in stock again
   sum = sum + ROUND(q * cost, 2)
   all = all + ROUND(q * cost, 2)
   DO Out WITH code + "  " + LEFT(descr, 27) + STR(stock, 9, 2) + STR(minimum, 9, 2) + STR(q, 9, 2) + STR(ROUND(q * cost, 2), 10, 2)
NEXT
USE
IF n = 0
   DO Out WITH "Nothing: there is enough of everything."
ELSE
   DO Out WITH SPACE(64) + Money(sum)
   DO Out WITH ""
   DO Out WITH "All together" + SPACE(52) + Money(all)
   IF n = 60
      DO Out WITH "These are the first 60: there can be more."
   ENDIF
ENDIF
DO Done
RETURN

* Print the list of orders that should have been paid
PROCEDURE PrintDue
LOCAL sum := 0.00, page := 0
IF .NOT. PrintTo("overdue.prn")
   RETURN
ENDIF
SELECT orders
SET FILTER TO .NOT. paid .AND. day + terms < today
GO TOP
SET CONSOLE OFF                         && only on paper
SET PRINT ON
DO WHILE .NOT. EOF()
   IF page = 0 .OR. PROW() > 58
      IF page > 0
         EJECT
      ENDIF
      page = page + 1
      ? "OVERDUE ORDERS  ", today, "      page", STR(page, 2)
      ?
      ? " Order  Name             Day              Amount  Pay before   Days late"
      ? REPLICATE("-", 71)
   ENDIF
   ? STR(number, 6) + "  " + name, day, Money(amount) + " ", day + terms, STR(today - (day + terms), 9)
   sum = sum + amount
   SKIP
ENDDO
? REPLICATE("-", 71)
? "  Total                           " + Money(sum)
SET PRINT OFF
SET CONSOLE ON
EJECT
SET PRINTER TO
SET FILTER TO
RETURN

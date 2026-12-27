* Print the list of orders that should have been paid
PROCEDURE PrintDue
LOCAL sum := 0.00, page := 0
* PrintTo() asks: on paper or in a file? The rest of this program is the same for both
IF .NOT. PrintTo("overdue.prn")
   RETURN
ENDIF
SELECT orders
SET FILTER TO .NOT. paid .AND. day + terms < today && the same orders as on the screen
GO TOP
SET CONSOLE OFF                         && only on paper
SET PRINT ON
* With SET PRINT ON everything that ? shows goes to the printer. PROW() is the line on the page
DO WHILE .NOT. EOF()
   IF page = 0 .OR. PROW() > 58                 && the first page, or this one is full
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

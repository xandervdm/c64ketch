* Orders that should have been paid
* It shows: calculating with dates. A date plus a number is a later date; two dates give the days between them
PROCEDURE Overdue
* month and more: the total up to 30 days late, and of the rest
LOCAL late, month := 0.00, more := 0.00
DO Title WITH "OVERDUE ORDERS"
@ 3, 0 SAY " Order  Name             Day              Amount  Pay before   Days late"
SELECT orders
SET FILTER TO .NOT. paid .AND. day + terms < today
GO TOP
DO WHILE .NOT. EOF()
   late = today - (day + terms)
   ? STR(number, 6) + "  " + name, day, Money(amount) + " ", day + terms, STR(late, 9) + IIF(late > 60, " !", "")
   IF late > 30
      more = more + amount
   ELSE
      month = month + amount
   ENDIF
   * The page is full: wait, make it empty, and put the cursor back under the heading
   IF ROW() > 19
      Ask("RETURN for more", CHR(13))
      @ 4, 0 CLEAR
      @ 3, 72 SAY ""
   ENDIF
   SKIP
ENDDO
SET FILTER TO
@ 21, 1 SAY "Up to 30 days late" + Money(month) + "     More" + Money(more) + "     Together" + Money(month + more)
* The totals stand at the bottom; the same list can go to paper
IF Ask("RETURN: leave   (P)rint this list", "P" + CHR(13)) = "P"
   DO PrintDue
ENDIF
RETURN

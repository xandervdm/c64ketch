* Orders that should have been paid
PROCEDURE Overdue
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
   IF ROW() > 19
      Ask("RETURN for more", CHR(13))
      @ 4, 0 CLEAR
      @ 3, 72 SAY ""
   ENDIF
   SKIP
ENDDO
SET FILTER TO
@ 21, 1 SAY "Up to 30 days late" + Money(month) + "     More" + Money(more) + "     Together" + Money(month + more)
IF Ask("RETURN: leave   (P)rint this list", "P" + CHR(13)) = "P"
   DO PrintDue
ENDIF
RETURN

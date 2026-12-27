* Who owes money, the oldest invoice first, and how many days too late
PROCEDURE Owing
* The invoices stand in the order in which they were made: so the oldest comes first by itself
LOCAL all := 0.00, late := 0.00, left, d
IF .NOT. Report("Who owes money", "    No  Date        Pay before  Customer                    To pay Days late")
   RETURN
ENDIF
DO Open WITH "invoice"
GO TOP
DO WHILE .NOT. EOF() .AND. .NOT. _stop
   IF kind = "I" .AND. paid <> total
      left = total - paid
      d = DATE() - due
      all = all + left
      IF d > 0
         late = late + left
      ENDIF
      DO Out WITH STR(number, 6) + "  " + DTOC(day) + "  " + DTOC(due) + "  " + LEFT(name, 22) + Money(left) + IIF(d > 0, STR(d, 10), "")
   ENDIF
   SKIP
ENDDO
USE
DO Out WITH ""
DO Out WITH SPACE(32) + "Together              " + Money(all)
DO Out WITH SPACE(32) + "Of which too late     " + Money(late)
DO Done
RETURN

* For each month: how many invoices, without the tax, the tax, with it, and what was paid. So you know what to tell the tax office
PROCEDURE Totals
* It shows: totals for each month in arrays, so each table is read only once. c: how many, a: without tax, b: tax, p: paid
LOCAL c[12], a[12], b[12], p[12], d, n := 12, m, i, first, t, names := "JanFebMarAprMayJunJulAugSepOctNovDec"
LOCAL c0 := 0, a0 := 0.00, b0 := 0.00, p0 := 0.00
USE settings
t = TRIM(taxname)
USE
d = DATE() - 335
d = d - DAY(d) + 1
DO Title WITH "Totals and " + t
@ 6, 10 SAY "The first month: any day in it  " GET d VALID .NOT. EMPTY(d)
@ 8, 10 SAY "How many months, 1 to 12        " GET n PICTURE "99" RANGE 1, 12
DO Tell WITH "RETURN: next field.  RUN/STOP: leave"
READ
IF LASTKEY() = 27 .OR. .NOT. Report("Totals and " + t, "Month      Invoices" + RIGHT("     Without " + t, 13) + RIGHT(SPACE(14) + t, 14) + "         Total          Paid")
   RETURN
ENDIF
* A month as one number: years * 12 + months. So the difference between two is a number of months
first = YEAR(d) * 12 + MONTH(d) - 1
FOR i = 1 TO 12
   c[i] = 0
   STORE 0.00 TO a[i], b[i], p[i]
NEXT
DO Open WITH "invoice"
GO TOP
DO WHILE .NOT. EOF()
   i = YEAR(day) * 12 + MONTH(day) - first
   IF kind = "I" .AND. i > 0 .AND. i <= n
      c[i] = c[i] + 1
      a[i] = a[i] + net
      b[i] = b[i] + tax
   ENDIF
   SKIP
ENDDO
DO Open WITH "payment"
GO TOP
DO WHILE .NOT. EOF()
   i = YEAR(day) * 12 + MONTH(day) - first
   IF i > 0 .AND. i <= n
      p[i] = p[i] + amount
   ENDIF
   SKIP
ENDDO
USE
FOR i = 1 TO n
   m = first + i - 1
   DO Out WITH SUBSTR(names, m % 12 * 3 + 1, 3) + STR(INT(m / 12), 5) + STR(c[i], 11) + " " + Money(a[i]) + "  " + Money(b[i]) + "  " + Money(a[i] + b[i]) + "  " + Money(p[i])
   c0 = c0 + c[i]
   a0 = a0 + a[i]
   b0 = b0 + b[i]
   p0 = p0 + p[i]
NEXT
DO Out WITH ""
DO Out WITH "Together" + STR(c0, 11) + " " + Money(a0) + "  " + Money(b0) + "  " + Money(a0 + b0) + "  " + Money(p0)
DO Done
RETURN

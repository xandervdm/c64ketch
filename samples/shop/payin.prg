* Payments: choose the invoice from those that are not paid yet, until RUN/STOP
PROCEDURE PayIn
LOCAL c[7], h[7], p[7]
c[1] = "number"
c[2] = "day"
c[3] = "name"
c[4] = "due"
c[5] = "total"
c[6] = "paid"
h[1] = "No"
h[2] = "Date"
h[3] = "Customer"
h[4] = "Pay before"
h[5] = "Total"
h[6] = "Paid"
STORE "" TO p[1], p[2], p[4], p[5], p[6]
p[3] = REPLICATE("X", 19)                      && so that all of them fit in 80 characters
DO WHILE .T.
   DO Open WITH "invoice"
   SET FILTER TO kind = "I" .AND. paid <> total
   GO TOP
   IF EOF()
      USE
      DO Warn WITH "Everything is paid."
      RETURN
   ENDIF
   DO Title WITH "Which invoice is paid?"
   DO Keys WITH "RETURN: this one   (F)ind a number or a name", "+ and - for a page, HOME, CLR   RUN/STOP: leave"
   DBEDIT(2, 0, 21, 79, c, "PayKey", p, h)
   IF LASTKEY() <> 13
      SET FILTER TO
      USE
      RETURN
   ENDIF
   * PayOne needs these after the table is closed
   _rec = RECNO()
   _no = number
   _cust = custno
   _name = TRIM(name)
   _total = total
   _paid = paid
   SET FILTER TO
   USE
   DO PayOne
ENDDO

* The keys of the list: RETURN chooses, F finds
FUNCTION PayKey(what, col)
LOCAL k := LASTKEY(), s, n, r
IF what < 4
   RETURN 1
ENDIF
IF k = 13 .OR. k = 27
   RETURN 0
ENDIF
IF UPPER(CHR(k)) = "F"
   s = UPPER(Line("Number, or a part of the name:", 20))
   IF .NOT. EMPTY(s)
      DO Tell WITH "Looking ..."
      n = VAL(s)
      r = RECNO()
      GO TOP
      IF n > 0
         LOCATE REST FOR number = n
      ELSE
         LOCATE REST FOR s $ UPPER(name)
      ENDIF
      IF .NOT. FOUND()
         GO r
         DO Warn WITH "Not found, or paid already."
      ENDIF
   ENDIF
   DO Keys WITH "RETURN: this one   (F)ind a number or a name", "+ and - for a page, HOME, CLR   RUN/STOP: leave"
ENDIF
RETURN 1

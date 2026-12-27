* The quote or invoice on the screen: to look at, or to change its lines. Gives the key that ended it, or a blank
FUNCTION DocLines(change)
LOCAL i := 1, k, again := .T.
IF change
   SELECT 3
   USE article
   DO Order WITH "artcode", "code"
   IF _n = 0
      DO DocScreen WITH .T.
      DO DocAdd WITH 0
   ENDIF
ENDIF
DO WHILE .T.
   IF again
      DO DocScreen WITH change
      again = .F.
   ENDIF
   i = MAX(MIN(i, _n), 1)
   @ 5 + i, 0 TO 5 + i, 78 INVERT
   k = INKEY(0)
   @ 5 + i, 0 TO 5 + i, 78 INVERT
   DO CASE
   CASE k = 24                                  && cursor down
      i = i + 1
   CASE k = 5                                   && cursor up
      i = i - 1
   CASE k = 27                                  && RUN/STOP
      IF .NOT. change .OR. _n = 0 .OR. Ask("Leave without saving (Y/N)?", "YN") = "Y"
         k = " "
         EXIT
      ENDIF
      again = .T.
   CASE change .AND. (k = 13 .AND. _n > 0)
      DO DocAdd WITH i
      again = .T.
   OTHERWISE
      k = UPPER(CHR(k))
      IF change
         DO CASE
         CASE k = "A" .OR. k = "T"
            DO DocAdd WITH IIF(k = "A", 0, -1)
            i = _n
            again = .T.
         CASE k = "D" .AND. _n > 0
            * Take the line out of all four arrays: the ones below it move up
            ADEL(_t, i)
            ADEL(_q, i)
            ADEL(_p, i)
            ADEL(_r, i)
            _n = _n - 1
            again = .T.
         CASE k = "H"
            DO DocHead
            again = .T.
         CASE k = "S" .AND. _n > 0
            EXIT
         ENDCASE
      ELSEIF k = "P" .OR. (k $ "EI" .AND. _kind = "Q") .OR. (k = "C" .AND. _kind = "I")
         EXIT
      ENDIF
   ENDCASE
ENDDO
IF change
   USE
   SELECT 1
ENDIF
RETURN k

* All of it: the head, the lines, the total and the keys
PROCEDURE DocScreen(change)
* It shows: a list of our own, without DBEDIT(). INVERT turns the line under the bar, and once more turns it back
LOCAL i
DO Totals
DO Title WITH KindName(_kind) + IIF(_no = 0, "", " " + LTRIM(STR(_no))) + " for " + _name
@ 2, 0 SAY "Date " + DTOC(_day) + IIF(_kind = "Q", "", "    To pay before " + DTOC(_due)) + IIF(EMPTY(_ref), "", "    Reference " + _ref)
@ 4, 0 SAY "Code       Description                    Quantity            Price     Amount"
FOR i = 1 TO _n
   DO DocRow WITH i
NEXT
DO DocSum
IF change
   DO Keys WITH "(A)dd an article   (T)ext line   RETURN: change the line   (D)elete the line", "(H)ead: date and reference   (S)ave   RUN/STOP: leave"
ELSE
   DO Keys WITH "(P)rint   " + IIF(_kind = "Q", "(E)dit   (I)nvoice of this quote", "(C)redit note") + "   RUN/STOP: back to the list", ""
ENDIF
RETURN

* Line i. The pieces of _t[i]: code 1 to 10, description 11 to 40, unit 41 to 46
PROCEDURE DocRow(i)
@ 5 + i, 0 SAY LEFT(_t[i], 10) + " " + SUBSTR(_t[i], 11, 30) + STR(_q[i], 9, 2) + " " + SUBSTR(_t[i], 41, 6) + STR(_p[i], 10, 2) + STR(ROUND(_q[i] * _p[i], 2), 11, 2)
RETURN

* The total, and the tax in it or on top of it
PROCEDURE DocSum
SET COLOR TO GR+/B
@ 21, 0 SAY SPACE(79)
@ 21, 58 SAY "Total" + STR(_total, 15, 2)
IF _tax <> 0
   @ 21, 0 SAY IIF(_incl, "", "Without " + _taxname + " " + LTRIM(STR(_net, 12, 2)) + "   ") + _taxname + IIF(_incl, " in it ", " ") + LTRIM(STR(_tax, 12, 2))
ENDIF
SET COLOR TO W+/B
RETURN

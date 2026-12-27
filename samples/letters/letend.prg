* Who has won?
PROCEDURE LetEnd
* It shows: a banner that blinks until RETURN, by drawing it again in another colour every 0.4 seconds
LOCAL i := 0, k := 0, s, u, p, x, best
best = MAX(_pts[1], IIF(_players = 2, _pts[2], 0))
s = IIF(_pts[1] = _pts[2], "Nobody wins: it is a draw!", Who(IIF(_pts[1] > _pts[2], 1, 2)) + " wins!") && a draw, or the one with more points
SET COLOR TO W/N, N/W, N
CLEAR
FOR p = 1 TO 40
   @ RANDOM(23), RANDOM(38) * 2 SAY IIF(p % 4 = 0, "*", ".")
NEXT
FOR p = 1 TO 2
   IF p = 1
      SET COLOR TO W+/R
   ELSE
      SET COLOR TO N/BG
   ENDIF
   @ 11 + p * 3, 24 CLEAR TO 12 + p * 3, 55
   @ 11 + p * 3, 26 SAY Who(p)
   @ 11 + p * 3, 47 SAY STR(_pts[p], 6)
   @ 12 + p * 3, 26 SAY LTRIM(STR(LEN(_won) - LEN(STRTRAN(_won, STR(p, 1), "")))) + " rounds"
NEXT
SET COLOR TO GR+/N
IF best > _high
   _high = best
   @ 20, 24 SAY LTRIM(STR(best)) + " is the best of today!"
ENDIF
SET COLOR TO W+/N
@ 22, 24 SAY "Press RETURN"
x = 40 - INT(LEN(s) / 2)
DO WHILE k <> 13
   i = IIF(i = 3, 1, i + 1)                     && 1, 2, 3, 1, 2, 3 ...
   DO CASE
   CASE i = 1
      SET COLOR TO N/GR+
   CASE i = 2
      SET COLOR TO N/G+
   OTHERWISE
      SET COLOR TO N/R+
   ENDCASE
   @ 4, 20 CLEAR TO 8, 59
   @ 6, x SAY s
   u = SECONDS() + 0.4
   DO WHILE SECONDS() < u .AND. k <> 13
      k = INKEY()
   ENDDO
ENDDO
RETURN

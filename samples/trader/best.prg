* The ten best; a new one is added first
PROCEDURE Best(who, all)
LOCAL a[11], n := 0, i
DO Say WITH "One moment ..."
IF FILE("best.dbf")
   USE best
ELSE
   CREATE TABLE best (points N(9), captain C(20), harbour C(11))
ENDIF
IF .NOT. EMPTY(who)
   APPEND BLANK
   REPLACE points WITH all, captain WITH who, harbour WITH _town[_port]
ENDIF
GO TOP
DO WHILE .NOT. EOF()                            && sorted by hand: the best 10 stay
   n = MIN(n + 1, 11)
   * ASORT() puts the lowest first. So the points are taken off 99,999,999: then the most points come first
   a[n] = STR(99999999 - points, 9) + captain + harbour
   ASORT(a, 1, n)
   SKIP
ENDDO
IF n = 11                                       && the last one goes from the table
   LOCATE FOR STR(99999999 - points, 9) + captain + harbour == a[11]
   DELETE
   PACK
ENDIF
IF .NOT. EMPTY(who)
   COMMIT
ENDIF
USE
SET COLOR TO W+/B, N/W, B
CLEAR
SET COLOR TO GR+/B
@ 2, 20 SAY "The best captains of the Seven Harbours"
SET COLOR TO W+/B
IF n = 0
   @ 5, 20 SAY "Nobody yet."
ENDIF
FOR i = 1 TO MIN(n, 10)
   @ 4 + i, 20 SAY STR(i, 2) + "  " + SUBSTR(a[i], 10, 20) + TRANSFORM(99999999 - VAL(LEFT(a[i], 9)), "99,999,999") + "  " + SUBSTR(a[i], 30, 11)
NEXT
DO Say WITH "Press a key."
INKEY(0)
RETURN

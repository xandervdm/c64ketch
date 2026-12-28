* The game is over: the points, and are they the best of today?
PROCEDURE CoveEnd
* It shows: a box over the sea, and three voices of SOUND() at the same time
LOCAL i, k := 0
SET COLOR TO W+/R
@ 9, 20 CLEAR TO 15, 59
@ 10, 35 SAY "GAME OVER"
@ 12, 24 SAY LTRIM(STR(_points)) + " points, level " + LTRIM(STR(_level))
IF _points > _best
   _best = _points
   @ 12, 24 SAY LTRIM(STR(_points)) + " points: the best of today!"
   FOR i = 1 TO 3
      SOUND(330 + i * 110, 20, "P", i)
   NEXT
ELSE
   SOUND(110, 30, "S")
ENDIF
@ 14, 24 SAY "The button, space or RETURN"
* In the last seconds of a game a key or the button is often still down. So first forget the keys, wait until the button is up,
* and only then wait for a new one. Else nobody would see this box
CLEAR TYPEAHEAD
DO WHILE JOY(2, "F") .OR. JOY(0, "F")
ENDDO
DO WHILE k <> 13 .AND. k <> 32 .AND. .NOT. JOY(2, "F")
   k = INKEY()
ENDDO
RETURN

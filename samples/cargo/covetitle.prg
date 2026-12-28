* The title, with a small film: the pirates chase the boat, and then the boat chases them. .F.: the player wants to stop
FUNCTION CoveTitle
* It shows: big letters made of the blocks ▀, ▄ and █, and sprites that move while the program waits for a key
LOCAL x := -20, i, k, chase := .T., go := 0
SET COLOR TO GR+/B, N/W, B
CLEAR
* Two points above each other fit in one character: the upper one (▀), the lower one (▄), or both (█). So 4 lines give letters of 8 points high
@ 1, 2 SAY "▄▄▀▀▀▄▄ ▄▄▀▀▀▄▄ ██▀▀▀▄▄ ▄▄▀▀▀▄▄ ▄▄▀▀▀▄▄     ▄▄▀▀▀▄▄ ▄▄▀▀▀▄▄ ██   ██ ██▀▀▀▀▀"
@ 2, 2 SAY "██      ██▄▄▄██ ██▄▄▄▀▀ ██ ▄▄▄▄ ██   ██     ██      ██   ██ ██   ██ ██▄▄▄"
@ 3, 2 SAY "██   ▄▄ ██   ██ ██ ▀▄   ██   ██ ██   ██     ██   ▄▄ ██   ██ ▀▀▄ ▄▀▀ ██"
@ 4, 2 SAY "  ▀▀▀   ▀▀   ▀▀ ▀▀   ▀▀   ▀▀▀     ▀▀▀         ▀▀▀     ▀▀▀      ▀    ▀▀▀▀▀▀▀"
SET COLOR TO W+/G
@ 6, 0 CLEAR TO 6, 79                           && two shores, and the film between them
@ 10, 0 CLEAR TO 10, 79
SET COLOR TO W+/B
@ 12, 14 SAY "Collect all the cargo between the islands. Mind the pirates!"
@ 15, 32 SAY "a crate: 10 points"
@ 18, 32 SAY "a bomb: 50 points, and for a while"
@ 19, 32 SAY "you can sink the pirates: 200, 400, 800, 1600"
SET COLOR TO GR+/B
FOR i = 0 TO 1                                  && a big crate with thick lines: a television makes thin ones nearly white
   LINE(97, 117 + i, 110, 117 + i)
   LINE(97, 129 + i, 110, 129 + i)
   LINE(97 + i, 117, 97 + i, 130)
   LINE(109 + i, 117, 109 + i, 130)
   LINE(98 + i, 118, 109 + i, 129)
   LINE(108 + i, 118, 97 + i, 129)
NEXT
SET COLOR TO R+/B
DO Bomb WITH 100, 149                           && that one is in covemaze.prg
SET COLOR TO GR+/B
@ 21, 4 SAY "Start: the button of joystick 2, or the space bar for arrow keys or WASD"
SET COLOR TO W+/B
DO WhichSea
SET COLOR TO W/B
@ 24, 4 SAY "Q: stop"
@ 24, 18 SAY "RUN/STOP: end a game"
IF _best > 0
   @ 24, 54 SAY "Best of today " + LTRIM(STR(_best))
ENDIF
CLEAR TYPEAHEAD
DO WHILE JOY(2, "F") .OR. JOY(0, "F")           && the button is still down from the last game
ENDDO
* The film. x is the place of the first one in the row, the others follow at some distance. go tells how it ends: 1 play, 2 stop.
* INKEY() doesn't wait: it gives 0 if there is no key, so the film goes on
DO WHILE go = 0
   x = x + 2
   IF x > 460
      x = -20
      chase = .NOT. chase
   ENDIF
   * The boat is in front, or behind the four others. What is outside of the screen isn't shown
   SPRITE(1, IIF(chase, x, x - 120), 60, 1, 1, 1)
   FOR i = 1 TO 4
      SPRITE(i + 1, x - i * 22 - IIF(chase, 20, -22), 60, IIF(chase, _colour[i + 1], 14), 2, 1)
   NEXT
   k = INKEY()
   IF JOY(2, "F")
      go = 1
      _port = 2
   ELSEIF k = 32                                && the space bar
      go = 1
      _port = 0
   ELSEIF k = ASC("M") .OR. k = ASC("m")
      _newsea = .NOT. _newsea
      SET COLOR TO W+/B
      DO WhichSea
   ELSEIF k = ASC("Q") .OR. k = ASC("q")
      go = 2
   ENDIF
ENDDO
SPRITE(0)
CLEAR TYPEAHEAD
RETURN go = 1

* The line that M changes
PROCEDURE WhichSea
@ 23, 4 SAY "M: " + IIF(_newsea, "a new sea in every level     ", "the same sea in every level  ")
RETURN

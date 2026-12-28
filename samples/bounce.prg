* Five balls that bounce over the screen until you press a key
* It shows: MOVESPRITE(), which moves many sprites in one call. It wants four arrays: where each sprite is (x and y),
* and how far it goes in every step (dx and dy). It adds the steps to the places, and shows the sprites there
LOCAL x[5], y[5], dx[5], dy[5], i
CLEAR
@ 12, 30 SAY "Press a key to stop"
* One picture for all five. Every # is a point, a dot is empty
SHAPE(1)
SHAPE(1, 1, "..####..")
SHAPE(1, 2, ".######.")
SHAPE(1, 3, "########")
SHAPE(1, 4, "########")
SHAPE(1, 5, "########")
SHAPE(1, 6, ".######.")
SHAPE(1, 7, "..####..")
* Each ball has its own place, direction and colour. MOVESPRITE() doesn't switch a sprite on, so show it once with SPRITE()
FOR i = 1 TO 5
   x[i] = i * 50
   y[i] = i * 30
   dx[i] = IIF(i % 2 = 0, 2, -2)                && to the right, or with a minus to the left
   dy[i] = INT((i + 1) / 2)                     && 1, 1, 2, 2 or 3 points down
   SPRITE(i, x[i], y[i], i + 2)
NEXT
i = 0
DO WHILE INKEY() = 0
   * Wait until the C64 has drawn the picture down to line 232. So every picture shows one step, not two or none: that is what
   * makes it smooth. PEEK(53266) is the line that is drawn now
   DO WHILE PEEK(53266) < 232
   ENDDO
   MOVESPRITE(x, y, dx, dy)                     && all five, in one call
   * Look at one ball in every step: for all five there is no time between two pictures. At an edge it must go the other way
   i = IIF(i = 5, 1, i + 1)
   IF x[i] < 10
      dx[i] = 2
   ELSEIF x[i] > 300
      dx[i] = -2
   ENDIF
   IF y[i] < 15
      dy[i] = ABS(dy[i])
   ELSEIF y[i] > 178
      dy[i] = -ABS(dy[i])
   ENDIF
ENDDO
SPRITE(0)                                       && no sprites any more

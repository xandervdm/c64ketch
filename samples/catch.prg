* Catch what falls, with a joystick in port 2 or the keys A and D. It ends when you miss three.
* It is explained in docs/REFERENCE.md, Graphics and sound.
* It shows: sprites, the joystick, sound and a line. x is where the plate is; fx and fy where the thing falls
LOCAL x := 150, fx := 50, fy := 0, points := 0, missed := 0
CLEAR
* The pictures: 1 is the plate, 2 what falls. Every character is a point, a blank is nothing
SHAPE(1)
SHAPE(1, 1, "##                    ##")
SHAPE(1, 2, " ##                  ##")
SHAPE(1, 3, "  ####################")
SHAPE(1, 4, "   ##################")
SHAPE(2)
SHAPE(2, 1, "   ##")
SHAPE(2, 2, "  ####")
SHAPE(2, 3, " ######")
SHAPE(2, 4, "  ####")
SHAPE(2, 5, "   ##")
LINE(0, 199, 319, 199)                          && the ground
SPRITE(1, x, 180, 3, 1)                 && the plate
SPRITE(2, fx, fy, 7, 2)                 && what falls
* Every round of this loop is one step of the game: move, look, and draw
DO WHILE missed < 3
   x = x + (JOY(2, "X") + JOY(0, "X")) * 5      && -1 to the left, 1 to the right, 0 if nothing is pressed
   x = MIN(MAX(x, 0), 296)                      && not outside of the screen
   SPRITE(1, x, 180)
   fy = fy + 2 + points / 10            && faster and faster
   SPRITE(2, fx, fy)
   IF HIT(1, 2)                                 && do they touch? Then it is caught
      points = points + 1
      SOUND(880, 4)
      fy = 0
   ELSEIF fy > 195                              && it is on the ground
      missed = missed + 1
      SOUND(110, 9, "S")
      fy = 0
   ENDIF
   * The next one, somewhere at the top
   IF fy = 0
      fx = RANDOM(300)
      @ 0, 0 SAY points
   ENDIF
ENDDO
SPRITE(0)                                       && no sprites any more
CLEAR TYPEAHEAD                                 && forget the keys that were held
@ 12, 30 SAY "You have " + LTRIM(STR(points)) + " points"

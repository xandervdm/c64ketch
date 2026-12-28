* CARGO COVE: collect the cargo between the islands, and mind the four pirates. For a joystick in port 2, or the cursor keys, or W, A, S and D.
* It shows how a quick game is made. In every turn five sprites move, one pirate thinks, and all is done in 40 thousandths of a second:
* - The maze is only looked at in the colour memory ($CC00, one byte for 8 x 8 points): PEEK() is much quicker than SUBSTR().
* - From crossing to crossing is 24 points: 8 turns of 3 points. A pirate only thinks at a crossing, and each one in other turns.
* - What is done in every turn uses LOCALs without arrays: x1 = x1 + u1 takes 0.6 ms, x[i] = x[i] + u[i] three times as long.
* - A crate that is collected takes several turns: first its colours, then the sound and the points, and later the score on the screen.
* Voyage() calls only what is in this file, because the sprites are off while the drive works.
* HOW TO READ THIS. docs/CARGO.md tells the story of the game, from a small version on. The files, in the best order:
*   coveshapes.prg   the two pictures: easy
*   covetitle.prg    the title, with a small film
*   covemaze.prg     the sea: islands, crates and bombs
*   cargo.prg        this file: the game itself. First the main program, then Voyage()
*   covenew.prg      another sea, made by chance
*   coveend.prg      "game over"
* Only this file and what it needs is in memory all the time. The others are loaded when they are called.
*
* THE MAIN PROGRAM. Three loops inside each other: a game, a level, a boat. PUBLIC variables are for all files; their names
* begin with _ so that they can't be mistaken for a LOCAL.
*   _points _level _boats _best     what is shown in the line at the top
*   _crates    how much cargo there still is
*   _port      2: joystick, 0: the keys
*   _newsea    .T.: another sea in every level
*   _steady _wait _line   to wait for the screen: see Compass
*   _h _v      the two directions that a pirate would like: see Order
*   _look _back _go _mx _my   what the four directions mean: see Compass
LOCAL how
PUBLIC _points, _level, _boats, _best := 0, _crates, _port, _steady, _wait, _line, _newsea := .F., _h, _v
PUBLIC _look[4], _back[4], _go[4], _mx[4], _my[4], _colour[4]
SET CURSOR OFF
DO CoveShapes                                   && this also loads KETCH.GAME
DO Compass
SOUND(0, 1)                                     && silence, but it switches the volume on: then a computer that sleeps is awake in time
* One time through this loop is one game. CoveTitle() gives .F. if the player wants to stop
DO WHILE CoveTitle()
   _points = 0
   _level = 1
   _boats = 3
   * One time through this loop is one level
   DO WHILE _boats > 0
      DO CoveMaze
      how = 0
      DO WHILE how <> 2 .AND. _boats > 0        && until all cargo is there, or the boats are gone
         DO Status
         * Voyage() is one boat, until it is lost (1), has all the cargo (2) or the player wants to stop (3)
         how = Voyage()
         IF how = 1
            _boats = _boats - 1
         ELSEIF how = 3
            _boats = 0
         ENDIF
      ENDDO
      IF how = 2
         DO Message WITH "All the cargo is on board!"
         FOR how = 1 TO 6
            SOUND(262 + how * 65, 9, "P", how % 3 + 1)
            DO Pause WITH 0.15
         NEXT
         DO Pause WITH 1
         _level = _level + 1
      ENDIF
   ENDDO
   DO CoveEnd
ENDDO
SET COLOR TO
CLEAR
SET CURSOR ON
? "Goodbye."
RETURN

* What the four directions mean: 1 up, 2 left, 3 down, 4 right
PROCEDURE Compass
* In the whole game a direction is a number from 1 to 4. These arrays tell what to do with it, so nobody needs four IFs.
* The colour memory begins at 52224. It has one byte for every block of 8 by 8 points, 40 in a line. So one block to the right
* is 1 further, and one block down is 40 further. A crossing is 2 blocks wide and high, and an island between two of them is 1:
*      . . #      The address of a crossing is that of the block in its corner at the top left.
*      . . #      Right of it: + 2 is the island (#) or the water between, + 3 the next crossing.
*      # # #      Below it: + 80 and + 120, because a line is 40. Left: - 1 and - 3. Up: - 40 and - 120
LOCAL i
FOR i = 1 TO 4
   _back[i] = IIF(i > 2, i - 2, i + 2)          && the opposite direction
   _mx[i] = 0                                   && points in a turn
   _my[i] = 0
NEXT
_my[1] = -3
_mx[2] = -3
_my[3] = 3
_mx[4] = 3
_go[1] = -120                                   && from crossing to crossing, in the colour memory: 40 bytes a line
_go[2] = -3
_go[3] = 120
_go[4] = 3
_look[1] = -40                                  && from a crossing to the place where an island can be
_look[2] = -1
_look[3] = 80
_look[4] = 2
_colour[1] = 4                                  && of the pirates. Not red: that is for the bombs
_colour[2] = 3
_colour[3] = 13
_colour[4] = 8
* Where to see that the picture is ready. 678 is 0 on an American C64 (NTSC): that has only 7 lines from 256 on, so there it is line 232
_wait = IIF(PEEK(678) = 0, 53266, 53265)
_line = IIF(PEEK(678) = 0, 232, 128)
* Does that ever come? The simulator in tests/c64 draws no lines: then the game doesn't wait
i = 0
DO WHILE PEEK(_wait) < _line .AND. i < 200
   i = i + 1
ENDDO
_steady = i < 200
RETURN

* One boat sails until something happens. 1: a pirate has it, 2: all cargo is on board, 3: RUN/STOP
* For pirate 1: x1, y1 is its place in points, u1, v1 how it moves, d1 its direction, a1 the crossing it goes to (an address), c1 its colour
* The boat has bx, by, ux, uy, bd and bp for the same
FUNCTION Voyage
* It is one long loop, and that is on purpose: calling a procedure takes 1 ms, and there are only 40 for a turn. For the same reason
* every pirate has variables of its own (x1, x2, x3, x4) in place of an array x[4].
*
* In every turn, in this order:
*   1  one pirate thinks                        some 10 ms
*   2  wait for the screen
*   3  four pirates move                        11 ms
*   4  the helmsman: joystick or keys            2 ms
*   5  the boat: turn, go on, or stop            6 ms
*   6  cargo: is there a crate?                  2 ms
*   7  who touches whom?                         2 ms
* Eight turns are a round: in that time everybody sails from one crossing to the next. n counts them.
*
*   wish     the direction that the player wants. bd: the one that the boat has. bo: the opposite of that
*   left     how many turns to the next crossing. 0: the boat is at one
*   hunt     .T.: the pirates hunt. clock: after how many rounds that changes
*   power    how many rounds the pirates are still afraid. bonus: the points for the next one that sinks
*   job, at  a crate that is being taken away, and where it was
*   shown    the score that is on the screen
LOCAL x1, y1, u1, v1, a1, d1 := 1, c1 := 4
LOCAL x2, y2, u2, v2, a2, d2 := 1, c2 := 3
LOCAL x3, y3, u3, v3, a3, d3 := 1, c3 := 13
LOCAL x4, y4, u4, v4, a4, d4 := 1, c4 := 8
LOCAL bx := 152, by := 88, ux := 0, uy := 0, bp := 52683, bd := 4, bo := 2
LOCAL n, i, j := 64, k, wish := 4, left := 0, was := -1, oldx := 0, oldy := 0, from, how := 0
LOCAL hunt := .F., clock, power := 0, bonus, job := 0, at, shown, tone := 440
from = IIF(_port = 2, 56320, 203)               && where the joystick, or the key that is down, can be seen
clock = MAX(18 - _level * 3, 6)                 && rounds of 8 turns: first the pirates stay near their corners, then they hunt
shown = _points
DO Home WITH x1, y1, u1, v1, a1, 1
DO Home WITH x2, y2, u2, v2, a2, 2
DO Home WITH x3, y3, u3, v3, a3, 3
DO Home WITH x4, y4, u4, v4, a4, 4
* sprite, x, y, colour, picture, size. Later only the first three are needed: the rest stays as it is
SPRITE(1, bx, by, 1, 1, 1)
SPRITE(2, x1, y1, c1, 2, 1)
SPRITE(3, x2, y2, c2, 2, 1)
SPRITE(4, x3, y3, c3, 2, 1)
SPRITE(5, x4, y4, c4, 2, 1)
DO Message WITH "Level " + LTRIM(STR(_level)) + ". Ready?"
FOR i = 1 TO 5                                  && a short tune: C, E, G, E, high C
   SOUND(VAL(SUBSTR("262330392330523", i * 3 - 2, 3)), 6, "P", 2)
   DO Pause WITH 0.3
NEXT
DO Message WITH ""
PEEK(53278)                                     && forget what has touched before
DO WHILE how = 0
   FOR n = 1 TO 8
      * 1 THINKING
      * A pirate only has to choose once in 8 turns, at a crossing. There are four of them, so there are two turns for each: in the
      * first Order() or Anywhere() puts two directions in _h and _v, in the second Choose() takes the one that is free.
      * n = 1 and 2 are for pirate 1, 3 and 4 for pirate 2, and so on. That is why the pirates are never at a crossing at the same time,
      * and why every turn takes about as long: a game that waits now and then looks worse than one that is a bit slower.
      * IF n < 5 first: then it takes three questions at most to find the right place, and not seven
      IF n < 5
         IF n = 1
            IF c1 <> 4
               DO Anywhere
            ELSEIF hunt                         && the first goes to the boat
               DO Order WITH bx - x1, by - y1
            ELSE
               DO Order WITH 8 - x1, 16 - y1
            ENDIF
         ELSEIF n = 2
            d1 = Choose(a1, _back[d1])
            a1 = a1 + _go[d1]
            u1 = _mx[d1]
            v1 = _my[d1]
         ELSEIF n = 3
            IF c2 <> 3
               DO Anywhere
            ELSEIF hunt                         && the second to a place in front of it
               DO Order WITH bx + ux * 16 - x2, by + uy * 16 - y2
            ELSE
               DO Order WITH 296 - x2, 16 - y2
            ENDIF
         ELSE
            IF j < 64
               was = -1
            ENDIF
            d2 = Choose(a2, _back[d2])
            a2 = a2 + _go[d2]
            u2 = _mx[d2]
            v2 = _my[d2]
         ENDIF
      ELSEIF n = 5
         IF c3 <> 13
            DO Anywhere
         ELSEIF hunt                            && the third to a place behind it
            DO Order WITH bx - ux * 16 - x3, by - uy * 16 - y3
         ELSE
            DO Order WITH 8 - x3, 160 - y3
         ENDIF
      ELSEIF n = 6
         d3 = Choose(a3, _back[d3])
         a3 = a3 + _go[d3]
         u3 = _mx[d3]
         v3 = _my[d3]
      ELSEIF n = 7
         IF c4 = 8 .AND. _level > 1 .AND. hunt .AND. RANDOM(3) > 1
            DO Order WITH bx - x4, by - y4      && the fourth only hunts from level 2 on, and not always
         ELSE
            DO Anywhere
         ENDIF
         IF shown <> _points                    && the score, at most once in 8 turns: that takes 6 ms
            shown = _points
            @ 0, 7 SAY shown
         ENDIF
      ELSE
         IF j < 64
            was = -1
         ENDIF
         d4 = Choose(a4, _back[d4])
         a4 = a4 + _go[d4]
         u4 = _mx[d4]
         v4 = _my[d4]
      ENDIF
      * (An American C64 has 60 pictures a second. See Compass)
      * 2 WAITING
      * The screen is drawn 50 times a second, from the top down. If a sprite moves while it is drawn, it can be torn in two. So wait
      * until the last line of the picture is ready: address 53265 is 128 or more from line 256 on.
      * The work of one turn is more than one picture and less than two. So every turn takes two: 25 in a second, always the same
      IF _steady
         DO WHILE PEEK(_wait) < _line
         ENDDO
      ENDIF
      * 3 THE PIRATES MOVE
      * Each has a place (x, y) and a step (u, v), which is -3, 0 or 3. No question is needed here
      x1 = x1 + u1
      y1 = y1 + v1
      SPRITE(2, x1, y1)
      x2 = x2 + u2
      y2 = y2 + v2
      SPRITE(3, x2, y2)
      x3 = x3 + u3
      y3 = y3 + v3
      SPRITE(4, x3, y3)
      x4 = x4 + u4
      y4 = y4 + v4
      SPRITE(5, x4, y4)
      * 4 THE HELMSMAN
      * PEEK(from) is quick and tells if something has changed. Only then JOY() must tell what, because that takes 3 ms.
      * wish is remembered until the next crossing: so the player can steer a little too early, and that feels good.
      * The number of a key doesn't tell all: with two keys down it is one of them, and up is down with SHIFT. So as long as a key is
      * down (below 64), "was = -1" above lets it look again, at n = 4 and 8. In every turn it would take too long
      j = PEEK(from)
      IF j <> was
         was = j
         i = JOY(_port, "X")
         k = JOY(_port, "Y")
         * Two directions at once: the new one counts, because fingers let go of the old key a little later
         IF i <> oldx
            wish = IIF(i <> 0, 3 + i, IIF(k <> 0, 2 + k, wish))
            oldx = i
         ENDIF
         IF k <> oldy
            wish = IIF(k <> 0, 2 + k, IIF(i <> 0, 3 + i, wish))
            oldy = k
         ENDIF
      ENDIF
      * 5 THE BOAT
      * Between two crossings it can only go on or back. At a crossing (left = 0) it looks if there is water where the player wants to go;
      * if not, it goes on; and if there is an island in front of it, it stops
      IF left = 0                               && the boat is at a crossing: turn, or go on, or stop at an island
         IF PEEK(bp + _look[wish]) = 22         && 22 is the colour of the sea: white on blue
            bd = wish
            left = 8
         ELSEIF PEEK(bp + _look[bd]) = 22
            left = 8
         ENDIF
         IF left > 0
            bo = _back[bd]
            bp = bp + _go[bd]
            ux = _mx[bd]
            uy = _my[bd]
         ENDIF
      ELSEIF wish = bo                          && turning back can be done anywhere
         bo = bd
         bd = wish
         left = 8 - left
         bp = bp + _go[bd]
         ux = -ux
         uy = -uy
      ELSEIF left > 5 .AND. wish <> bd          && 3 or 6 points too late: go back to the crossing, if the way is free there
         k = bp - _go[bd]
         IF PEEK(k + _look[wish]) = 22
            i = 8 - left
            bx = bx - ux * i
            by = by - uy * i
            bd = wish
            bo = _back[bd]
            bp = k + _go[bd]
            ux = _mx[bd]
            uy = _my[bd]
            left = 8
         ENDIF
      ENDIF
      * Here the boat moves, whatever was decided above
      IF left > 0
         bx = bx + ux
         by = by + uy
         left = left - 1
         SPRITE(1, bx, by)
      ENDIF
      * 6 CARGO
      * There is no list of the crates: the colour of a crossing tells what lies there. 118 is yellow on blue (7 * 16 + 6): a crate.
      * 166 is red on blue: a bomb. To take it away it gets the colour 102, blue on blue: it is still there, but nobody sees it.
      * That is 4 blocks, the sound and the points: too much for one turn. So job counts the steps, one in each turn:
      * 0 nothing, 1 a crate and 2 a bomb of which the upper half is gone, 3 and 4 the same without the lower half
      IF job = 0
         IF left = 3
            k = PEEK(bp)
            IF k > 102
               at = bp
               POKE(at, 102)
               POKE(at + 1, 102)
               job = IIF(k = 166, 2, 1)
            ENDIF
         ENDIF
      ELSEIF job < 3
         POKE(at + 40, 102)
         POKE(at + 41, 102)
         job = job + 2
      ELSE
         _crates = _crates - 1
         IF job = 3
            _points = _points + 10
            tone = 960 - tone                   && 440 and 520 in turn
            SOUND(tone, 2)
         ELSE
            _points = _points + 50              && a bomb: now the pirates are afraid
            SOUND(200, 9, "N")
            power = MAX(23 - _level * 3, 8)
            bonus = 200
            c1 = 14
            c2 = 14
            c3 = 14
            c4 = 14
            DO Paint WITH c1, c2, c3, c4
         ENDIF
         job = 0
         IF _crates = 0
            how = 2
            EXIT
         ENDIF
      ENDIF
      * 7 WHO TOUCHES WHOM?
      * The C64 notes which sprites have touched: 1 is the boat, 2, 4, 8 and 16 are the pirates. So with the boat the number is odd.
      * Only touching isn't enough to lose the boat: the two must be less than 10 points from each other, across and down together.
      * They are 16 wide, so then they are nearly half over each other. A pirate that is afraid sinks as soon as it is touched.
      * To see who it was the number is taken apart, the biggest first: 21 is 16 + 4 + 1, so pirate 4, pirate 2 and the boat
      k = PEEK(53278)
      IF k > 0
         IF k % 2 = 1
            i = 0
            IF k > 15
               k = k - 16
               IF ABS(bx - x4) + ABS(by - y4) < IIF(c4 = 8, 10, 22)
                  i = 4
               ENDIF
            ENDIF
            IF k > 7
               k = k - 8
               IF ABS(bx - x3) + ABS(by - y3) < IIF(c3 = 13, 10, 22)
                  i = 3
               ENDIF
            ENDIF
            IF k > 3
               k = k - 4
               IF ABS(bx - x2) + ABS(by - y2) < IIF(c2 = 3, 10, 22)
                  i = 2
               ENDIF
            ENDIF
            IF k > 1
               k = k - 2
               IF ABS(bx - x1) + ABS(by - y1) < IIF(c1 = 4, 10, 22)
                  i = 1
               ENDIF
            ENDIF
            IF i > 0
               IF IIF(i = 1, c1, IIF(i = 2, c2, IIF(i = 3, c3, c4))) = _colour[i]
                  how = 1
                  EXIT
               ENDIF
               _points = _points + bonus        && sunk: it begins again in its corner, and isn't afraid any more
               bonus = bonus * 2
               SOUND(700, 13, "S", 2)
               IF i = 1
                  DO Home WITH x1, y1, u1, v1, a1, 1
                  c1 = 4
               ELSEIF i = 2
                  DO Home WITH x2, y2, u2, v2, a2, 2
                  c2 = 3
               ELSEIF i = 3
                  DO Home WITH x3, y3, u3, v3, a3, 3
                  c3 = 13
               ELSE
                  DO Home WITH x4, y4, u4, v4, a4, 4
                  c4 = 8
               ENDIF
               DO Paint WITH c1, c2, c3, c4
            ENDIF
         ENDIF
      ENDIF
   NEXT
   * After every round of 8 turns: is the time of the bomb over? Do they begin to hunt, or stop with it?
   IF PEEK(203) = 63                            && RUN/STOP is down
      how = 3
   ENDIF
   IF power > 0
      power = power - 1
      IF power < 5                              && nearly over: they blink
         k = IIF(power % 2 = 0, 14, 1)
         c1 = IIF(c1 = 4 .OR. power = 0, 4, k)
         c2 = IIF(c2 = 3 .OR. power = 0, 3, k)
         c3 = IIF(c3 = 13 .OR. power = 0, 13, k)
         c4 = IIF(c4 = 8 .OR. power = 0, 8, k)
         DO Paint WITH c1, c2, c3, c4
      ENDIF
   ELSE
      clock = clock - 1
      IF clock = 0
         hunt = .NOT. hunt
         clock = IIF(hunt, 40 + _level * 10, MAX(18 - _level * 3, 6))
      ENDIF
   ENDIF
ENDDO
* The end of the voyage
IF how = 1                                      && the boat goes down
   FOR i = 1 TO 12
      SPRITE(1, bx, by, IIF(i % 2 = 0, 1, 2))
      SOUND(640 - i * 45, 3, "S")
      DO Pause WITH 0.1
   NEXT
ENDIF
SPRITE(0)
CLEAR TYPEAHEAD
RETURN how

* The colours of the pirates. SPRITE() can do it too, but these four are the places in the C64 where it writes them: that is quicker
PROCEDURE Paint(a, b, c, d)
POKE(53288, a)
POKE(53289, b)
POKE(53290, c)
POKE(53291, d)
RETURN

* Pirate i goes to its corner. The first five are changed here, so DO ... WITH gives the variables themselves
PROCEDURE Home(x, y, u, v, a, i)
x = IIF(i % 2 = 1, 8, 296)
y = IIF(i < 3, 16, 160)
u = 0
v = 0
a = 52224 + y * 5 + IIF(i % 2 = 1, 1, 37)
RETURN

* The two directions that lead to a place a points to the right and b down, in _h and _v: the longest way first.
* This is all that the pirates know. They don't look for the shortest way round the islands, and that gives the player a chance.
* Each has another place in mind: the boat, a place in front of it, or one behind it. So they come from different sides
PROCEDURE Order(a, b)
IF a > 0
   _h = 4
ELSE
   _h = 2
   a = -a
ENDIF
IF b > 0
   _v = 3
ELSE
   _v = 1
   b = -b
ENDIF
IF b > a
   a = _h
   _h = _v
   _v = a
ENDIF
RETURN

* Or just two directions, for a pirate that is afraid or doesn't know where the boat is
PROCEDURE Anywhere
_h = RANDOM(4)
_v = IIF(_h = 4, 1, _h + 1)
RETURN

* Where a pirate goes at crossing p: _h or _v if there is no island, else another way. Never back to where it comes from (from):
* else it could sail to and fro between two crossings for ever. This must be quick, so it asks as little as possible
FUNCTION Choose(p, from)
IF _h <> from
   IF PEEK(p + _look[_h]) = 22
      RETURN _h
   ENDIF
ENDIF
IF _v <> from
   IF PEEK(p + _look[_v]) = 22
      RETURN _v
   ENDIF
ENDIF
_v = IIF(_v > 2, _v - 2, _v + 2)
IF _v <> from
   IF PEEK(p + _look[_v]) = 22
      RETURN _v
   ENDIF
ENDIF
RETURN IIF(_h > 2, _h - 2, _h + 2)              && there are no dead ends, so this one is free

* The line above the sea
PROCEDURE Status
SET COLOR TO W+/B
@ 0, 2 SAY "Score"
@ 0, 7 SAY _points
@ 0, 26 SAY "Level " + LTRIM(STR(_level))
@ 0, 42 SAY "Boats " + STR(_boats, 1)
@ 0, 58 SAY "Best " + LTRIM(STR(MAX(_best, _points)))
RETURN

* The line below it
PROCEDURE Message(s)
@ 24, 0 CLEAR TO 24, 79
@ 24, 40 - INT(LEN(s) / 2) SAY s
RETURN

* Do nothing for t seconds. SECONDS() has steps of 1/60
PROCEDURE Pause(t)
t = t + SECONDS()
DO WHILE SECONDS() < t
ENDDO
RETURN

* CARGO COVE: collect the cargo between the islands, and mind the pirates: four of them, and five from level 3 on. For a joystick in port 2, or the cursor keys, or W, A, S and D.
* It shows how a quick game is made. In every turn up to six sprites move, a pirate thinks, and all is done in 40 thousandths of a second:
* - MOVESPRITE() moves all boats in one call.
* - The maze is only looked at in the colour memory ($CC00, one byte for 8 x 8 points): PEEK() is much quicker than SUBSTR().
* - From crossing to crossing is 24 points: 8 turns of 3 points. A pirate only thinks at a crossing, and each one in another turn.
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
*   _wait _line   to wait for the screen: see Compass
*   _colour _homex _homey   of the boats: 1 is yours, 2 to 6 the pirates
*   _h _v      the two directions that a pirate would like: see Order
*   _look _back _go _mx _my _aheadx _aheady   what the four directions mean: see Compass
LOCAL how
PUBLIC _points, _level, _boats, _best := 0, _crates, _port, _wait, _line, _newsea := .F., _h, _v
PUBLIC _look[4], _back[4], _go[4], _mx[4], _my[4], _aheadx[4], _aheady[4], _colour[6], _homex[6], _homey[6]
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
FOR i = 1 TO 4
   _aheadx[i] = _mx[i] * 16                     && two crossings further
   _aheady[i] = _my[i] * 16
NEXT
* Where to see that the picture is ready: line 256 and further, then the number in 53265 is 128 or more. 678 is 0 on an American C64 (NTSC):
* that has only 7 lines from 256 on, so there it is line 232, which is in 53266
_wait = IIF(PEEK(678) = 0, 53266, 53265)
_line = IIF(PEEK(678) = 0, 232, 128)
* Your boat is white. The pirates: purple, cyan, light green, orange and yellow. Not red, that is for the bombs. And where each begins
FOR i = 1 TO 6
   _colour[i] = VAL(SUBSTR(" 1 4 313 8 7", i * 2 - 1, 2))
   _homex[i] = VAL(SUBSTR("152  8296  8296152", i * 3 - 2, 3))
   _homey[i] = VAL(SUBSTR(" 88 16 16160160 16", i * 3 - 2, 3))
NEXT
RETURN

* One boat sails until something happens. 1: a pirate has it, 2: all cargo is on board, 3: RUN/STOP
FUNCTION Voyage
* It is one long loop. In every turn, in this order:
*   1  the helmsman: joystick or keys
*   2  the boat: turn, go on, or stop
*   3  wait for the screen, and move everybody
*   4  cargo: is there a crate?
*   5  who touches whom?
*   6  a pirate thinks
* Eight turns are a round: in that time everybody sails from one crossing to the next. n counts them.
*
* All boats are in arrays. The number of an element is that of the sprite: 1 is yours, and 2 to 6 are the pirates
*   x y dx dy  where it is, in points, and how it moves: these four are for MOVESPRITE()
*   a d        the crossing that it goes to (an address), and its direction
*   c          its colour. A pirate with another one than in _colour[] is afraid
* And the rest
*   wish       the direction that the player wants. bd: the one that the boat has. bo: the opposite of that
*   left       how many turns to the next crossing. 0: the boat is at one
*   hunt       .T.: the pirates hunt. clock: after how many rounds that changes
*   power      how many rounds the pirates are still afraid. bonus: the points for the next one that sinks
*   job, at    a crate that is being taken away, and where it was
*   p q goes   the pirate that thinks, and the one that goes: see 6. last: the last one, 5 or 6
*   shown      the score that is on the screen
LOCAL x[6], y[6], dx[6], dy[6], a[6], d[6], c[6]
LOCAL n, i, j, k, p := 2, goes := .T., q, behind, last, from, how := 0, wish := 4, bd := 4, bo := 2, left := 0, was := -1, oldx := 0, oldy := 0
LOCAL hunt := .F., clock, power := 0, bonus, job := 0, at, shown, tone := 440
from = IIF(_port = 2, 56320, 203)               && where the joystick, or the key that is down, can be seen
clock = MAX(18 - _level * 3, 6)                 && rounds of 8 turns: first the pirates stay near their corners, then they hunt
last = IIF(_level < 3, 5, 6)                    && from level 3 on there are five pirates
shown = _points
FOR i = 1 TO 6
   d[i] = 1
   c[i] = _colour[i]
   DO Home WITH i, x, y, dx, dy, a
   IF i <= last
      SPRITE(i, x[i], y[i], c[i], IIF(i = 1, 1, 2), 1)         && sprite, x, y, colour, picture, size
   ENDIF
NEXT
DO Message WITH "Level " + LTRIM(STR(_level)) + ". " + IIF(_level = 3, "Now there are five pirates. ", "") + "Ready?"
FOR i = 1 TO 5                                  && a short tune: C, E, G, E, high C
   SOUND(VAL(SUBSTR("262330392330523", i * 3 - 2, 3)), 6, "P", 2)
   DO Pause WITH 0.3
NEXT
DO Message WITH ""
PEEK(53278)                                     && forget what has touched before
DO WHILE how = 0
   FOR n = 1 TO 8
      * 1 THE HELMSMAN
      * PEEK(from) is quick and tells if something has changed. Only then JOY() must tell what, because that takes 3 ms.
      * wish is remembered until the next crossing: so the player can steer a little too early, and that feels good.
      * The number of a key doesn't tell all: with two keys down it is one of them, and up is down with SHIFT. So "was = -1" in 6 lets it
      * look again in every second turn, also if nothing seems to have changed. In all turns that would take too long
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
      * 2 THE BOAT
      * Nearly always it just sails on: one question is enough to see that. Only at a crossing (left = 0), or if the player wants another
      * way, there is something to do. k is the crossing where it is or was, and i the direction that it takes there
      IF left = 0 .OR. wish <> bd
         i = 0                                  && 0: nothing changes
         IF left = 0
            k = a[1]
            left = 1                            && if it can't go anywhere: then it is 0 again below
            IF PEEK(k + _look[wish]) = 22       && 22 is the colour of the sea: white on blue
               i = wish
               left = 8
            ELSEIF PEEK(k + _look[bd]) = 22
               i = bd                           && not there, but straight on
               left = 8
            ELSE
               dx[1] = 0                        && an island: stop
               dy[1] = 0
            ENDIF
         ELSEIF wish = bo                       && turning back can be done anywhere
            k = a[1]
            i = wish
            left = 8 - left
         ELSEIF left > 5                        && 3 or 6 points too late: go back to the crossing, if the way is free there
            k = a[1] - _go[bd]
            IF PEEK(k + _look[wish]) = 22
               i = wish
               x[1] = x[1] - dx[1] * (8 - left)
               y[1] = y[1] - dy[1] * (8 - left)
               left = 8
            ENDIF
         ENDIF
         IF i > 0
            bd = i
            bo = _back[i]
            a[1] = k + _go[i]
            dx[1] = _mx[i]
            dy[1] = _my[i]
         ENDIF
      ENDIF
      left = left - 1
      * 3 EVERYBODY MOVES
      * The screen is drawn 50 times a second, from the top down. If a sprite moves while it is drawn, it can be torn in two. So wait until
      * the picture is ready. The work of a turn is more than one picture and less than two: so a turn takes two, and there are 25 in a second.
      * (WAITSCREEN() does the same, but if you come 2 ms too late it waits for a whole picture more. This loop forgives that. Compass has
      * the numbers: an American C64 has other ones, and 60 pictures a second)
      DO WHILE PEEK(_wait) < _line
      ENDDO
      MOVESPRITE(x, y, dx, dy)                  && all six in one call
      * 4 CARGO
      * There is no list of the crates: the colour of a crossing tells what lies there. 118 is yellow on blue (7 * 16 + 6): a crate.
      * 166 is red on blue: a bomb. To take it away it gets the colour 102, blue on blue: it is still there, but nobody sees it.
      * That is 4 blocks, the sound and the points: too much for one turn. So job counts the steps, one in each turn:
      * 0 nothing, 1 a crate and 2 a bomb of which the upper half is gone, 3 and 4 the same without the lower half
      IF job = 0
         IF left = 3
            k = PEEK(a[1])
            IF k > 102
               at = a[1]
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
            FOR i = 2 TO last
               c[i] = 14
               POKE(53286 + i, 14)              && here the C64 keeps the colours of the sprites
            NEXT
         ENDIF
         job = 0
         IF _crates = 0
            how = 2
            EXIT
         ENDIF
      ENDIF
      * 5 WHO TOUCHES WHOM?
      * The C64 notes which sprites have touched: 1 is the boat, 2, 4, 8, 16 and 32 are the pirates. So with the boat the number is odd.
      * Only touching isn't enough to lose the boat: the two must be less than 10 points from each other, across and down together.
      * They are 16 wide, so then they are nearly half over each other. A pirate that is afraid sinks as soon as it is touched.
      * To see who it was the number is taken apart, the biggest first: 21 is 16 + 4 + 1, so sprites 5, 3 and 1
      k = PEEK(53278)
      IF k > 0
         IF k % 2 = 1
            i = 0
            IF k > 31
               k = k - 32
               IF ABS(x[1] - x[6]) + ABS(y[1] - y[6]) < IIF(c[6] = _colour[6], 10, 22)
                  i = 6
               ENDIF
            ENDIF
            IF k > 15
               k = k - 16
               IF ABS(x[1] - x[5]) + ABS(y[1] - y[5]) < IIF(c[5] = _colour[5], 10, 22)
                  i = 5
               ENDIF
            ENDIF
            IF k > 7
               k = k - 8
               IF ABS(x[1] - x[4]) + ABS(y[1] - y[4]) < IIF(c[4] = _colour[4], 10, 22)
                  i = 4
               ENDIF
            ENDIF
            IF k > 3
               k = k - 4
               IF ABS(x[1] - x[3]) + ABS(y[1] - y[3]) < IIF(c[3] = _colour[3], 10, 22)
                  i = 3
               ENDIF
            ENDIF
            IF k > 1
               IF ABS(x[1] - x[2]) + ABS(y[1] - y[2]) < IIF(c[2] = _colour[2], 10, 22)
                  i = 2
               ENDIF
            ENDIF
            IF i > 0
               IF c[i] = _colour[i]
                  how = 1
                  EXIT
               ENDIF
               _points = _points + bonus        && sunk: it begins again in its corner, and isn't afraid any more
               bonus = bonus * 2
               SOUND(700, 13, "S", 2)
               DO Home WITH i, x, y, dx, dy, a
               c[i] = _colour[i]
               POKE(53286 + i, c[i])
            ENDIF
         ENDIF
      ENDIF
      * 6 A PIRATE THINKS
      * It only has to choose once in 8 turns, at a crossing. There are four of them, so each gets two turns: in the first Order() or
      * Anywhere() puts two directions in _h and _v, in the second it goes the way that is free. All at once would take too long.
      * So the pirates are never at a crossing at the same time, and every turn takes about as long: that looks smooth
      goes = .NOT. goes
      q = 0                                     && the pirate that goes in this turn
      IF goes
         q = p
         p = IIF(p = 5, 2, p + 1)               && who is next?
         IF p = 4
            IF shown <> _points                 && the score, at most once in 8 turns: that takes 6 ms
               shown = _points
               @ 0, 7 SAY shown
            ENDIF
         ENDIF
      ELSE
         IF p = 5 .AND. last = 6
            q = 6                               && for the fourth is no time left: it takes what is in _h and _v, and sails about without a plan
         ELSE
            was = -1                            && look at the joystick again: see 1
            IF .NOT. hunt .AND. c[p] = _colour[p]               && they go to their own corners now and then
               DO Order WITH _homex[p] - x[p], _homey[p] - y[p]
            ELSEIF c[p] <> _colour[p] .OR. (p = 5 .AND. (_level = 1 .OR. RANDOM(3) = 1))
               * Afraid, or the fourth: that one only hunts in level 2, and not always. This is so little work that the turn would be over
               * in one picture: so wait for the other one here
               DO Anywhere
               DO WHILE PEEK(_wait) < _line
               ENDDO
            ELSEIF p = 3                        && the second goes to a place in front of the boat
               DO Order WITH x[1] + _aheadx[bd] - x[3], y[1] + _aheady[bd] - y[3]
            ELSEIF p = 4                        && the third to a place behind it
               DO Order WITH x[1] - _aheadx[bd] - x[4], y[1] - _aheady[bd] - y[4]
            ELSE                                && and the others to the boat itself
               DO Order WITH x[1] - x[p], y[1] - y[p]
            ENDIF
         ENDIF
      ENDIF
      IF q > 0
         * Pirate q is at its crossing k: _h or _v if there is no island, else another way. Never back to where it comes from: else it could
         * sail to and fro between two crossings for ever. There are no dead ends, so the last way is free if the others aren't
         k = a[q]
         behind = _back[d[q]]
         i = _h
         IF i = behind .OR. PEEK(k + _look[i]) <> 22
            i = _v
            IF i = behind .OR. PEEK(k + _look[i]) <> 22
               i = _back[_v]
               IF i = behind .OR. PEEK(k + _look[i]) <> 22
                  i = _back[_h]
               ENDIF
            ENDIF
         ENDIF
         d[q] = i
         a[q] = k + _go[i]                      && the next crossing
         dx[q] = _mx[i]
         dy[q] = _my[i]
         IF q = 4 .AND. last = 6                && the fifth pirate has no turns of its own: it uses the end of this one, and the next
            IF power > 0
               DO Anywhere
            ELSE
               DO Order WITH x[1] - x[6], y[1] - y[6]           && it goes straight to the boat, and never rests
            ENDIF
         ENDIF
      ENDIF
   NEXT
   * After every round of 8 turns: does the player want to stop? Do the pirates begin to hunt, or stop with it?
   IF PEEK(203) = 63                            && RUN/STOP is down
      how = 3
   ENDIF
   IF power > 0
      power = power - 1
      IF power < 5                              && nearly over: they blink
         FOR i = 2 TO last
            IF c[i] <> _colour[i]
               c[i] = IIF(power = 0, _colour[i], IIF(power % 2 = 0, 14, 1))
               POKE(53286 + i, c[i])
            ENDIF
         NEXT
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
      SPRITE(1, x[1], y[1], IIF(i % 2 = 0, 1, 2))
      SOUND(640 - i * 45, 3, "S")
      DO Pause WITH 0.1
   NEXT
ENDIF
SPRITE(0)
CLEAR TYPEAHEAD
RETURN how

* Boat i goes to where it begins. An array that is handed to a procedure is the array itself, not a copy: so this changes those of Voyage()
PROCEDURE Home(i, x, y, dx, dy, a)
x[i] = _homex[i]
y[i] = _homey[i]
dx[i] = 0
dy[i] = 0
a[i] = 52224 + y[i] * 5 + INT(x[i] / 8)         && INT(), or it would have decimals, and calculating with it would be slow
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

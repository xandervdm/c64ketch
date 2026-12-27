* CARGO COVE, a speed test: can Ketch do a maze chase game? A boat sails between the islands, and four pirates hunt it.
* There is no score, no cargo and no sound yet. RUN/STOP ends it, and then it tells how many turns a second it did.
* In VICE: python3 tools/runhere.py bench/cove.prg
* How it stays fast:
* - The maze is only looked at in the colour memory ($CC00, one byte for 8 x 8 points): PEEK() is much quicker than SUBSTR().
* - From crossing to crossing is 24 points: 8 turns of 3 points. A pirate only thinks at a crossing, and each one in other turns.
* - What is done in every turn uses LOCALs without arrays: x1 = x1 + u1 takes 0.6 ms, x[i] = x[i] + u[i] three times as long.
LOCAL k := " ", n, s
PUBLIC _look[4], _sea, _h, _v, _steady, _time
SET CURSOR OFF
DO Pictures                                     && this also loads KETCH.GAME
DO WHILE k <> "Q"
   DO Islands
   SET COLOR TO GR+/B
   @ 0, 2 SAY "CARGO COVE, a speed test"
   SET COLOR TO W+/B
   @ 23, 2 SAY "(S)teady: 25 turns a second   (F)ull speed   (Q)uit"
   k = " "
   DO WHILE .NOT. k $ "SFQ"
      k = UPPER(CHR(INKEY(0)))
   ENDDO
   IF k <> "Q"
      _steady = (k = "S")
      @ 23, 0 CLEAR TO 23, 79
      @ 23, 2 SAY "Sail away with joystick 2, or W A S D. RUN/STOP ends it"
      n = Sail(Way())
      SPRITE(0)
      CLEAR TYPEAHEAD
      s = LTRIM(STR(n)) + " turns in " + LTRIM(STR(_time, 8, 1)) + " seconds"
      IF _time > 0
         s = s + ": " + LTRIM(STR(n / _time, 8, 1)) + " a second"
      ENDIF
      @ 23, 0 CLEAR TO 23, 79
      @ 23, 2 SAY s + ". Press RETURN"
      DO WHILE INKEY(0) <> 13
      ENDDO
   ENDIF
ENDDO
SET COLOR TO
CLEAR
SET CURSOR ON
RETURN

* Wait until somebody moves: 2 for the joystick in port 2, 0 for the keys
FUNCTION Way
DO WHILE .T.
   IF JOY(2, "X") <> 0 .OR. JOY(2, "Y") <> 0
      RETURN 2
   ENDIF
   IF JOY(0, "X") <> 0 .OR. JOY(0, "Y") <> 0 .OR. PEEK(203) = 63
      RETURN 0
   ENDIF
ENDDO

* The game. The directions are 1 up, 2 left, 3 down, 4 right
* For pirate 1: x1, y1 is its place in points, u1, v1 how it moves, d1 its direction, a1 the crossing it goes to (an address)
* The boat has bx, by, ux, uy, bd and bp for the same
FUNCTION Sail(port)
LOCAL back[4], go[4], mx[4], my[4]
LOCAL x1 := 8, y1 := 16, u1 := 0, v1 := 0, a1, d1 := 1
LOCAL x2 := 296, y2 := 16, u2 := 0, v2 := 0, a2, d2 := 1
LOCAL x3 := 8, y3 := 160, u3 := 0, v3 := 0, a3, d3 := 1
LOCAL x4 := 296, y4 := 160, u4 := 0, v4 := 0, a4, d4 := 1
LOCAL bx := 152, by := 88, ux := 0, uy := 0, bp, bd := 4, bo := 2
LOCAL n, i, j, k, count := 0, wish := 4, left := 0, was := -1, from, start, hit := .F.
from = IIF(port = 2, 56320, 203)                && where the joystick, or the key that is down, can be seen
FOR i = 1 TO 4
   back[i] = IIF(i > 2, i - 2, i + 2)           && the opposite direction
   mx[i] = 0
   my[i] = 0
NEXT
my[1] = -3                                      && points in a turn
mx[2] = -3
my[3] = 3
mx[4] = 3
go[1] = -120                                    && from crossing to crossing, in the colour memory: 40 bytes a line
go[2] = -3
go[3] = 120
go[4] = 3
_look[1] = -40                                  && from a crossing to the place where an island can be
_look[2] = -1
_look[3] = 80
_look[4] = 2
bp = 52224 + 11 * 40 + 19
_sea = PEEK(bp)
a1 = 52224 + 2 * 40 + 1
a2 = a1 + 36
a3 = a1 + 720
a4 = a3 + 36
SPRITE(1, bx, by, 1, 1)
SPRITE(2, x1, y1, 10, 2)
SPRITE(3, x2, y2, 3, 2)
SPRITE(4, x3, y3, 13, 2)
SPRITE(5, x4, y4, 8, 2)
i = 0                                           && the simulator in tests/c64 has no screen lines to wait for: then full speed
DO WHILE _steady .AND. PEEK(53265) < 128
   i = i + 1
   _steady = i < 200
ENDDO
start = SECONDS()
DO WHILE PEEK(203) <> 63
   count = count + 8
   FOR n = 1 TO 8
      * One pirate thinks: first where it would like to go, and in the next turn, at its crossing, where it can go
      IF n < 5
         IF n = 1                               && the first goes to the boat
            DO Order WITH bx - x1, by - y1
         ELSEIF n = 2
            d1 = Choose(a1, back[d1])
            a1 = a1 + go[d1]
            u1 = mx[d1]
            v1 = my[d1]
         ELSEIF n = 3                           && the second to a place in front of it
            DO Order WITH bx + ux * 16 - x2, by + uy * 16 - y2
         ELSE
            d2 = Choose(a2, back[d2])
            a2 = a2 + go[d2]
            u2 = mx[d2]
            v2 = my[d2]
         ENDIF
      ELSEIF n = 5                              && the third to a place behind it
         DO Order WITH bx - ux * 16 - x3, by - uy * 16 - y3
      ELSEIF n = 6
         d3 = Choose(a3, back[d3])
         a3 = a3 + go[d3]
         u3 = mx[d3]
         v3 = my[d3]
      ELSEIF n = 7                              && and the fourth just goes somewhere
         _h = RANDOM(4)
         _v = IIF(_h = 4, 1, _h + 1)
      ELSE
         d4 = Choose(a4, back[d4])
         a4 = a4 + go[d4]
         u4 = mx[d4]
         v4 = my[d4]
      ENDIF
      * Wait until the picture is ready (line 256 and further): so a turn always takes two pictures of 1/50 second
      IF _steady
         DO WHILE PEEK(53265) < 128
         ENDDO
      ENDIF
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
      * The helmsman: only look which way if something has changed. wish is remembered until the next crossing
      j = PEEK(from)
      IF j <> was
         was = j
         j = JOY(port, "X")
         IF j <> 0
            wish = 3 + j
         ELSE
            j = JOY(port, "Y")
            IF j <> 0
               wish = 2 + j
            ENDIF
         ENDIF
      ENDIF
      IF left = 0                               && the boat is at a crossing: turn, or go on, or stop at an island
         IF PEEK(bp + _look[wish]) = _sea
            bd = wish
            left = 8
         ELSEIF PEEK(bp + _look[bd]) = _sea
            left = 8
         ENDIF
         IF left > 0
            bo = back[bd]
            bp = bp + go[bd]
            ux = mx[bd]
            uy = my[bd]
         ENDIF
      ELSEIF wish = bo                          && turning back can be done anywhere
         bo = bd
         bd = wish
         left = 8 - left
         bp = bp + go[bd]
         ux = -ux
         uy = -uy
      ENDIF
      IF left > 0
         bx = bx + ux
         by = by + uy
         left = left - 1
         SPRITE(1, bx, by)
      ENDIF
      * The C64 notes which sprites have touched: 1 is the boat, so the number is odd. (HIT() would take 2 ms for each pirate)
      k = PEEK(53278)
      IF k > 0
         IF k % 2 = 1
            hit = .T.
         ENDIF
      ENDIF
   NEXT
   SPRITE(1, bx, by, IIF(hit, 7, 1))            && yellow: a pirate has the boat
   hit = .F.
ENDDO
_time = SECONDS() - start
RETURN count

* The two directions that lead to a place a points to the right and b down, in _h and _v: the longest way first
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

* Where a pirate goes at crossing p: _h or _v if there is no island, else another way. Never back to where it comes from
FUNCTION Choose(p, from)
IF _h <> from
   IF PEEK(p + _look[_h]) = _sea
      RETURN _h
   ENDIF
ENDIF
IF _v <> from
   IF PEEK(p + _look[_v]) = _sea
      RETURN _v
   ENDIF
ENDIF
_v = IIF(_v > 2, _v - 2, _v + 2)
IF _v <> from
   IF PEEK(p + _look[_v]) = _sea
      RETURN _v
   ENDIF
ENDIF
RETURN IIF(_h > 2, _h - 2, _h + 2)              && there are no dead ends, so this one is free

* The boat and the pirate. Both look the same from left and right, because there are only two pictures
PROCEDURE Pictures
SHAPE(1)
SHAPE(1, 1,  "       ##")
SHAPE(1, 2,  "       ##")
SHAPE(1, 3,  "    ########")
SHAPE(1, 4,  "   ##########")
SHAPE(1, 5,  "   ##########")
SHAPE(1, 6,  "  ############")
SHAPE(1, 7,  "  ############")
SHAPE(1, 8,  "       ##")
SHAPE(1, 9,  "       ##")
SHAPE(1, 10, "################")
SHAPE(1, 11, " ##  ##  ##  ##")
SHAPE(1, 12, " ##############")
SHAPE(1, 13, "  ############")
SHAPE(1, 14, "    ########")
SHAPE(2)
SHAPE(2, 1,  "       ##")
SHAPE(2, 2,  " ##############")
SHAPE(2, 3,  " ####      ####")
SHAPE(2, 4,  " ###  #  #  ###")
SHAPE(2, 5,  " ###        ###")
SHAPE(2, 6,  " ####  ##  ####")
SHAPE(2, 7,  " #####    #####")
SHAPE(2, 8,  "  ############")
SHAPE(2, 9,  "       ##")
SHAPE(2, 10, "##     ##     ##")
SHAPE(2, 11, "################")
SHAPE(2, 12, " # ## #### ## #")
SHAPE(2, 13, "  ############")
SHAPE(2, 14, "   ##########")
RETURN

* The maze: 13 crossings wide and 7 high. In the text a crossing is one character, and so is what is between two of them;
* on the screen a crossing is 16 by 16 points, and an island between them 8 wide
PROCEDURE Islands
LOCAL m[15], i, k, n, s, line, high
m[1]  = "###########################"
m[2]  = "#.....#...............#...#"
m[3]  = "#.#.#.#.#.###.#.#.###.#.#.#"
m[4]  = "#...#...#.###.#...###.....#"
m[5]  = "###.#.###.###.###.###.#.#.#"
m[6]  = "#.....###.............#...#"
m[7]  = "#.#######.#.#.#.###.#.#.#.#"
m[8]  = "#.........#.#.#.........#.#"
m[9]  = "#.#######.#.#.#.#######.#.#"
m[10] = "#...###.....#.....###.....#"
m[11] = "#.#.###.#.#.###.#.###.###.#"
m[12] = "#.....#...#...#.........#.#"
m[13] = "#.###.###.###.###.#.###.#.#"
m[14] = "#.................#.......#"
m[15] = "###########################"
SET COLOR TO W+/B, N/W, B
CLEAR
SET COLOR TO W+/G
line = 1
FOR i = 1 TO 15
   s = m[i] + "."
   high = IIF(i % 2 = 0, 1, 0)
   k = AT("#", s)
   DO WHILE k > 0                               && one block for all # that stand together
      n = AT(".", SUBSTR(s, k)) - 1
      @ line, INT((k - 1) * 1.5) * 2 CLEAR TO line + high, INT((k + n - 1) * 1.5) * 2 - 1
      s = REPLICATE(".", k + n - 1) + SUBSTR(s, k + n)
      k = AT("#", s)
   ENDDO
   line = line + high + 1
NEXT
RETURN

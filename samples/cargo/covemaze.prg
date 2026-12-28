* A new sea: the islands, a crate at every crossing, and four bombs
PROCEDURE CoveMaze
* It shows: a drawing made from texts, and small figures made with LINE() and PLOT(). The maze is only in m[]: anything else that fills m[] gives another one, if every crossing has two ways out
* A map in text is easy to change: # is land and a dot is water. It has 15 lines of 27 characters. In the lines and columns with an even
* number are the crossings, in the others what is between two of them. On the screen a crossing is 16 points, and what is between 8:
* that is why there is * 1.5 below. Crossing k, i of the 13 by 7 is character k * 2 in line i * 2
LOCAL m[15], i, k, n, s, c, line, high
IF _newsea                                      && chosen on the title screen
   SET COLOR TO W+/B
   DO Message WITH "Looking for a new sea ..."
   DO CoveNew WITH m
ELSE
   DO MazeText WITH m
ENDIF
SET COLOR TO W+/B, N/W, B
CLEAR
SET COLOR TO G+/G                               && light green on green: the trees
line = 1
FOR i = 1 TO 15
   s = m[i] + "."
   high = IIF(i % 2 = 0, 1, 0)                  && a crossing is two lines high, what is between two of them one
   k = AT("#", s)
   * AT() finds the first #, and AT() in the rest of the line the end of that piece. One block of land is much quicker than one for every #
   DO WHILE k > 0                               && one block for all # that stand together
      n = AT(".", SUBSTR(s, k)) - 1
      @ line, INT((k - 1) * 1.5) * 2 CLEAR TO line + high, INT((k + n - 1) * 1.5) * 2 - 1
      s = REPLICATE(".", k + n - 1) + SUBSTR(s, k + n)
      k = AT("#", s)
   ENDDO
   line = line + high + 1
NEXT
* The crates are only thin lines, so that the boats stand out. What lies at the crossings: 7 lines of 13. The boat begins at the middle one, so nothing is there
_crates = 0
FOR i = 1 TO 7
   line = i * 3 - 1
   FOR k = 1 TO 13
      c = k * 6 - 4
      * c * 4 because a character is 4 points wide, and line * 8 because it is 8 high. + 4 puts the figure in the middle
      IF SUBSTR(m[i * 2], k * 2, 1) = "#"       && no crossing but land
         SET COLOR TO G+/G
         @ line, c SAY " " + CHR(6) + CHR(5)
         @ line + 1, c SAY CHR(5) + " " + CHR(6)
      ELSEIF (i = 2 .OR. i = 6) .AND. (k = 2 .OR. k = 12)
         SET COLOR TO R+/B
         DO Bomb WITH c * 4 + 4, line * 8 + 4
         _crates = _crates + 1
      ELSEIF i <> 4 .OR. k <> 7
         SET COLOR TO GR+/B
         DO Crate WITH c * 4 + 4, line * 8 + 4
         _crates = _crates + 1
      ENDIF
   NEXT
NEXT
RETURN

* The sea that is always the same: 13 crossings wide and 7 high. In the text a crossing is one character, and so is what is between two of them
PROCEDURE MazeText(m)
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
RETURN

* A crate, 8 points wide and high. x, y: its corner at the top left
PROCEDURE Crate(x, y)
LINE(x, y, x + 7, y)
LINE(x, y + 7, x + 7, y + 7)
LINE(x, y, x, y + 7)
LINE(x + 7, y, x + 7, y + 7)
LINE(x, y, x + 7, y + 7)
LINE(x + 7, y, x, y + 7)
RETURN

* A bomb with a fuse that burns. 8 points wide without the sparks
PROCEDURE Bomb(x, y)
LOCAL i
LINE(x + 3, y - 1, x + 4, y - 1)                && the cap
LINE(x + 2, y, x + 5, y)
LINE(x + 1, y + 1, x + 6, y + 1)
FOR i = 2 TO 5
   LINE(x, y + i, x + 7, y + i)
NEXT
LINE(x + 1, y + 6, x + 6, y + 6)
LINE(x + 2, y + 7, x + 5, y + 7)
LINE(x + 2, y + 2, x + 2, y + 3, 0)             && 0 takes points away: it shines
PLOT(x + 5, y - 2)                              && the fuse, and three sparks
PLOT(x + 7, y - 4)
PLOT(x + 9, y - 2)
PLOT(x + 7, y - 1)
PLOT(x + 7, y - 2)
RETURN

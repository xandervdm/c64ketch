* A new sea: the islands, a crate at every crossing, and four cannonballs
PROCEDURE CoveMaze
* It shows: a drawing made from texts. The maze is only in m[]: anything else that fills m[] gives another one, if every crossing has two ways out
LOCAL m[15], i, k, n, s, c, line, high
DO MazeText WITH m
SET COLOR TO W+/B, N/W, B
CLEAR
SET COLOR TO G+/G                               && light green on green: the trees
line = 1
FOR i = 1 TO 15
   s = m[i] + "."
   high = IIF(i % 2 = 0, 1, 0)                  && a crossing is two lines high, what is between two of them one
   k = AT("#", s)
   DO WHILE k > 0                               && one block for all # that stand together
      n = AT(".", SUBSTR(s, k)) - 1
      @ line, INT((k - 1) * 1.5) * 2 CLEAR TO line + high, INT((k + n - 1) * 1.5) * 2 - 1
      s = REPLICATE(".", k + n - 1) + SUBSTR(s, k + n)
      k = AT("#", s)
   ENDDO
   line = line + high + 1
NEXT
* What lies at the crossings: 7 lines of 13. The boat begins at the middle one, so nothing is there
_crates = 0
FOR i = 1 TO 7
   line = i * 3 - 1
   FOR k = 1 TO 13
      c = k * 6 - 4
      IF SUBSTR(m[i * 2], k * 2, 1) = "#"       && no crossing but land
         SET COLOR TO G+/G
         @ line, c SAY " " + CHR(6) + CHR(5)
         @ line + 1, c SAY CHR(5) + " " + CHR(6)
      ELSEIF (i = 2 .OR. i = 6) .AND. (k = 2 .OR. k = 12)
         SET COLOR TO R+/B
         @ line, c SAY "▄██▄"
         @ line + 1, c SAY "▀██▀"
         _crates = _crates + 1
      ELSEIF i <> 4 .OR. k <> 7
         SET COLOR TO GR+/B
         @ line, c SAY " ▄▄ "
         @ line + 1, c SAY " ▀▀ "
         _crates = _crates + 1
      ENDIF
   NEXT
NEXT
RETURN

* The maze: 13 crossings wide and 7 high. In the text a crossing is one character, and so is what is between two of them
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

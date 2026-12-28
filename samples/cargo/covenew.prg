* Another sea: fills m[] with a maze made by chance. In it every crossing can be reached, and has at least two ways out
PROCEDURE CoveNew(m)
* It shows: a rule that needs no search. All crossings are open at first, with a rock on every corner between them. Then most rocks
* get one piece of land, to the right or down. Land that only grows to the right and down can never close a ring, so no water is shut in
LOCAL fk[5], fi[5], n := 0, i, k, r, c, j, ways, good
* 1 begin with rocks only     2 most get land
*     #######                     #######
*     #.....#                     #.....#       An ordinary maze program must remember which water it has been at. Here that isn't
*     #.#.#.#                     #.#.###       needed: follow a piece of land to the right or down, and again, and you always end
*     #.....#                     #.#...#       at the edge, never where you began. Without a ring no water is shut in.
*     #.#.#.#                     #.#.#.#       (The smallest sea: 3 by 3 crossings. The rocks are the four # in the middle)
*     #.....#                     #...#.#
*     #######                     #######
* m[] comes from CoveMaze. An array that is handed to a procedure is the array itself, so what is written here is there too
FOR i = 1 TO 15
   m[i] = IIF(i % 2 = 0, "#" + REPLICATE(".", 25) + "#", REPLICATE("#.", 13) + "#")
NEXT
m[1] = REPLICATE("#", 27)
m[15] = m[1]
* At most five big islands on a crossing, not near each other, and not where the boat begins or a bomb lies
FOR j = 1 TO 12
   k = RANDOM(11) + 1
   i = RANDOM(5) + 1
   good = n < 5 .AND. .NOT. (k = 7 .AND. i = 4) .AND. .NOT. ((k = 2 .OR. k = 12) .AND. (i = 2 .OR. i = 6))
   FOR c = 1 TO n
      IF ABS(k - fk[c]) + ABS(i - fi[c]) < 3
         good = .F.
      ENDIF
   NEXT
   IF good
      n = n + 1
      fk[n] = k
      fi[n] = i
      FOR r = i * 2 - 1 TO i * 2 + 1
         DO PutIn WITH m, r, k * 2 - 1, "###"
      NEXT
   ENDIF
NEXT
* The rocks: line r, place c. One that has land already is part of a big island
FOR r = 3 TO 13 STEP 2
   FOR c = 3 TO 25 STEP 2
      IF SUBSTR(m[r], c + 1, 1) = "." .AND. SUBSTR(m[r + 1], c, 1) = "." .AND. RANDOM(4) > 1
         IF RANDOM(2) = 1
            DO PutIn WITH m, r, c + 1, "#"
         ELSE
            DO PutIn WITH m, r + 1, c, "#"
         ENDIF
      ENDIF
   NEXT
NEXT
* 3 A crossing with one way out is a trap: dig another one. (Above that is the one at the right, at the bottom.) That can't shut in any water either: digging only makes more of it.
* Two conditions: not through the edge, and not into a big island, because that has no way out on the other side
FOR r = 2 TO 14 STEP 2
   FOR c = 2 TO 26 STEP 2
      IF SUBSTR(m[r], c, 1) = "."
         ways = IIF(SUBSTR(m[r], c - 1, 1) = ".", 1, 0) + IIF(SUBSTR(m[r], c + 1, 1) = ".", 1, 0)
         ways = ways + IIF(SUBSTR(m[r - 1], c, 1) = ".", 1, 0) + IIF(SUBSTR(m[r + 1], c, 1) = ".", 1, 0)
         k = RANDOM(4)                          && begin with any direction: 1 up, 2 left, 3 down, 4 right
         DO WHILE ways < 2
            i = IIF(k = 1, -1, IIF(k = 3, 1, 0))
            j = IIF(k = 2, -1, IIF(k = 4, 1, 0))
            IF r + i > 1 .AND. r + i < 15 .AND. c + j > 1 .AND. c + j < 27
               IF SUBSTR(m[r + i], c + j, 1) = "#" .AND. SUBSTR(m[r + i * 2], c + j * 2, 1) = "."
                  DO PutIn WITH m, r + i, c + j, "."
                  ways = ways + 1
               ENDIF
            ENDIF
            k = IIF(k = 4, 1, k + 1)
         ENDDO
      ENDIF
   NEXT
NEXT
RETURN

* Write s in line r of m, at place c
PROCEDURE PutIn(m, r, c, s)
m[r] = LEFT(m[r], c - 1) + s + SUBSTR(m[r], c + LEN(s))
RETURN

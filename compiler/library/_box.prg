* @ t, l, b, r BOX signs: the eight signs of the border, from the top left corner and clockwise; a ninth fills the box
* This is a part of C64 Ketch: the compiler adds it to a program that uses it. (Single and double lines need it only if the signs are in a variable)
FUNCTION _Box(t, l, b, r, s)
LOCAL i, w := MAX(r - l - 1, 0), line
IF LEN(s) < 8
   s = s + REPLICATE(IIF(LEN(s) = 0, " ", RIGHT(s, 1)), 8 - LEN(s))
ENDIF
@ t, l SAY LEFT(SUBSTR(s, 1, 1) + REPLICATE(SUBSTR(s, 2, 1), w) + SUBSTR(s, 3, 1), r - l + 1)
line = SUBSTR(s, 8, 1) + REPLICATE(SUBSTR(s, 9, 1), w) + SUBSTR(s, 4, 1)
FOR i = t + 1 TO b - 1
   IF LEN(s) > 8
      @ i, l SAY line
   ELSE
      @ i, l SAY SUBSTR(s, 8, 1)
      @ i, r SAY SUBSTR(s, 4, 1)
   ENDIF
NEXT
IF b > t
   * (A character in the last place of the screen would scroll it, so that corner stays empty)
   @ b, l SAY LEFT(SUBSTR(s, 7, 1) + REPLICATE(SUBSTR(s, 6, 1), w) + SUBSTR(s, 5, 1), r - l + IIF(b = 24 .AND. r = 79, 0, 1))
ENDIF
RETURN 0

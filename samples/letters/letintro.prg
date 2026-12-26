* The first screen: the name in big blocks, and two guns that practise. .F.: leave
FUNCTION LetIntro
LOCAL k
_level = 1
_players = 1
DO WHILE .T.
   DO BigTitle
   k = " "
   DO WHILE k $ " PL"
      SET COLOR TO GR+/N
      @ 15, 25 SAY "(P)layers: " + STR(_players, 1) + "      (L)evel: " + STR(_level, 1)
      k = Practise()
      IF k = "P"
         _players = 3 - _players
      ELSEIF k = "L"
         _level = 3 - _level
      ENDIF
   ENDDO
   DO CASE
   CASE k = "S"
      RETURN .T.
   CASE k = "Q"
      RETURN .F.
   CASE k = "H"
      DO LetHelp
   CASE k = "W"
      SET COLOR TO
      RUN dbu WITH "letters"                    && and DBU comes back to this program
   ENDCASE
ENDDO

* The big letters are 4 blocks wide and 5 high: five figures 0 to F for each, one for a line
PROCEDURE BigTitle
LOCAL n, i, j, c, b, x, y, shape, bits
shape = "F8E8869F998888F8888FF666F9DB9978B97" + "8888FF8E8FF6666F6666F8E8FE9EA97861E"
bits = "0000000100100011010001010110011110001001101010111100110111101111"
SET COLOR TO W/N, N/W, N
CLEAR
FOR i = 1 TO 26                                 && stars, above, between and beside the letters
   @ VAL(SUBSTR("00010713000107130001071302040609111214160203050810121517", i * 2 - 1, 2)), IIF(i < 13, i * 6, IIF(i % 2 = 0, 1, 77)) SAY IIF(i % 3 = 0, "*", ".")
NEXT
FOR n = 0 TO 13
   DO CASE
   CASE n % 7 = 0
      SET COLOR TO N/R+
   CASE n % 7 = 1
      SET COLOR TO N/GR+
   CASE n % 7 = 2
      SET COLOR TO N/G+
   CASE n % 7 = 3
      SET COLOR TO N/BG
   CASE n % 7 = 4
      SET COLOR TO N/B+
   CASE n % 7 = 5
      SET COLOR TO N/RB
   OTHERWISE
      SET COLOR TO N/W+
   ENDCASE
   x = 6 + n % 7 * 10
   y = IIF(n < 7, 2, 8)
   FOR i = 0 TO 4
      c = ASC(SUBSTR(shape, n * 5 + i + 1, 1))
      b = SUBSTR(bits, (c - IIF(c > 64, 55, 48)) * 4 + 1, 4)
      FOR j = 1 TO 4
         IF SUBSTR(b, j, 1) = "1"
            @ y + i, x + j * 2 - 2 SAY "  "
         ENDIF
      NEXT
   NEXT
   DO Blip WITH 16 + n * 3
NEXT
SET COLOR TO W+/N
@ 17, 35 SAY "(S)tart"
SET COLOR TO W/N
@ 19, 24 SAY "(H)ow to play   (W)ords   (Q)uit"
IF _high > 0
   SET COLOR TO BG+/N
   @ 21, 31 SAY "Best of today: " + LTRIM(STR(_high))
ENDIF
RETURN

* On both sides of the menu a letter falls, and a gun shoots it, until one of the keys of the menu. This calls nothing: the
* sprites are on
FUNCTION Practise
LOCAL x[2], y[2], c[2], g[2], b[2], p, k, j, at
FOR p = 1 TO 2
   y[p] = 0
   g[p] = p * 8                                 && the gun, in points from its left side
   b[p] = 0
NEXT
POKE(53264, 10)                                 && the right gun and its bullet: behind point 255
POKE(53249, 226)
POKE(53251, 226)
POKE(53253, 0)
POKE(53255, 0)
POKE(53248, g[1] + 24)
POKE(53250, g[2] + 8)
POKE(53269, 15)
DO WHILE .T.
   FOR p = 1 TO 2
      IF y[p] = 0                               && a new letter, in one of 5 columns
         c[p] = RANDOM(5) * 16 - 16
         x[p] = IIF(p = 1, 2, 62)
         j = c[p]
         DO WHILE j > 0
            j = j - 16
            x[p] = x[p] + 4
         ENDDO
         y[p] = 14
         at = 0
      ELSE
         at = RANDOM(4)
      ENDIF
      IF at < 2                                 && now and then it falls a line
         SET COLOR TO W/N
         IF y[p] > 14
            @ y[p], x[p] SAY "  "
         ENDIF
         y[p] = y[p] + 1
         IF y[p] > 20
            y[p] = 0
         ELSE
            IF p = 1
               SET COLOR TO N/GR+
            ELSE
               SET COLOR TO N/W
            ENDIF
            @ y[p], x[p] SAY " " + CHR(64 + RANDOM(26))
         ENDIF
      ENDIF
      IF g[p] < c[p]
         g[p] = g[p] + 2
      ELSEIF g[p] > c[p]
         g[p] = g[p] - 2
      ELSEIF b[p] = 0 .AND. y[p] > 0 .AND. y[p] < 20
         b[p] = 170
         POKE(53250 + p * 2, g[p] + IIF(p = 1, 24, 8))
      ENDIF
      POKE(53246 + p * 2, g[p] + IIF(p = 1, 24, 8))
      IF b[p] > 0
         b[p] = b[p] - 6
         IF y[p] > 0 .AND. b[p] <= y[p] * 8
            SET COLOR TO W/N
            @ y[p], x[p] SAY "  "
            y[p] = 0
            b[p] = 0
         ENDIF
         POKE(53251 + p * 2, IIF(b[p] = 0, 0, b[p] + 50))
      ENDIF
   NEXT
   k = INKEY()
   IF k <> 0
      k = IIF(k = 13, "S", UPPER(CHR(k)))
      IF k $ "SPLHWQ"
         EXIT
      ENDIF
   ENDIF
ENDDO
POKE(53269, 0)
SET COLOR TO W/N
FOR p = 1 TO 2
   IF y[p] > 0
      @ y[p], x[p] SAY "  "
   ENDIF
NEXT
RETURN k

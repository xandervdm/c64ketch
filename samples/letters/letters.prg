* FALLING LETTERS: shoot the letters of the word before the other player does. For one player against the computer, or two.
* The idea is that of "Alphabet Cadet" by John Ryan (RUN magazine, July 1988); the program, the words and the pictures are new.
* The words are in the table words.dbf: put your own in with DBU.
* Play() has the whole game in it and calls only what is in this file, because the sprites must be off while the drive works.
* It must be fast: no divisions (11 ms each), and GLIDE() moves all letters at once. It does some 20 turns in a second.
PARAMETERS back
LOCAL again := .T.
PUBLIC _level, _players, _word, _round, _rounds, _win, _quit, _high, _won
DECLARE _pts[2], _words[5]
_rounds = 5
_high = 0
SET CURSOR OFF
DO LetData
DO WHILE LetIntro()
   _pts[1] = 0
   _pts[2] = 0
   _round = 1
   _won = ""                                    && who won each round: 1 or 2
   _quit = .F.
   DO LetWords
   DO WHILE _round <= _rounds .AND. .NOT. _quit
      DO LetField
      DO Play
      IF .NOT. _quit
         DO LetRound
      ENDIF
      _round = _round + 1
   ENDDO
   IF .NOT. _quit
      DO LetEnd
   ENDIF
ENDDO
SET CURSOR ON
SET COLOR TO
CLEAR
IF PCOUNT() > 0
   RUN (back)
ENDIF
? "Goodbye."
RETURN

* One round. There are 10 columns for the letters; l[] is the letter in a column and y[] its line in points, 0: none
PROCEDURE Play
LOCAL l[10], y[10], gx[2], by[2], bc[2], need[2], have[2], col[10]
LOCAL n := 0, m := 1, i, p, o, c, x, j, k, dx, fire, goal := 0, look := 1, slow := .F., rest := 0, wide, start
wide = LEN(_word)
FOR i = 1 TO 10
   y[i] = 0
   l[i] = " "
   col[i] = i * 4
NEXT
FOR p = 1 TO 2
   gx[p] = p * 96 - 80                          && the gun, in points from the left side
   by[p] = 0                                    && the line of the bullet, 0: none
   bc[p] = 1
   need[p] = _word
   have[p] = ""
NEXT
GLIDE(l, col, y, 1, 192)                        && nothing moves yet: this loads the part of Ketch with GLIDE()
POKE(53250, gx[2] + 32)
POKE(53248, gx[1] + 32)
POKE(53249, 224)
POKE(53251, 224)
POKE(53253, 0)
POKE(53255, 0)
POKE(53264, 0)
POKE(53269, 15)
start = SECONDS()
_win = 0
DO WHILE _win = 0
   m = IIF(m = 1, 2, 1)
   GLIDE(l, col, y, IIF(_level = 1, 1, m), 192) && all letters go down: 1 point, or at level 2 1 and 2 in turn
   n = IIF(n = 10, 1, n + 1)
   IF y[n] = 0                                  && this column is free
      IF RANDOM(3) = 1
         l[n] = IIF(RANDOM(2) = 1, SUBSTR(_word, RANDOM(wide), 1), CHR(64 + RANDOM(26)))
         y[n] = 1
         DO Column WITH (col[n]), _level = 1 .AND. l[n] $ need[1]
      ENDIF
   ENDIF
   k = PEEK(203)                                && the key that is down
   IF k = 63
      _quit = .T.
      EXIT
   ENDIF
   FOR p = 1 TO 2
      dx = 0
      fire = .F.
      x = gx[p]
      IF p = 2 .AND. _players = 1               && the computer: look at one column in each turn
         IF rest > 0
            rest = rest - 1
         ELSEIF goal = 0
            look = IIF(look = 10, 1, look + 1)
            IF y[look] > 0 .AND. y[look] < 130
               IF l[look] $ need[2] .OR. (_level = 2 .AND. l[look] $ have[1])
                  goal = look
               ENDIF
            ENDIF
         ELSEIF y[goal] = 0 .OR. y[goal] > 150
            goal = 0
         ELSE
            j = goal * 16 - 16
            IF x = j
               fire = .T.
               IF by[2] = 0                     && then it rests: that decides how good it is
                  goal = 0
                  rest = IIF(_level = 1, 25 + RANDOM(50), RANDOM(20))
               ENDIF
            ELSE
               slow = .NOT. slow                && at level 1 it moves only every second turn
               IF slow .OR. _level = 2
                  dx = IIF(x < j, 4, -4)
               ENDIF
            ENDIF
         ENDIF
      ELSE
         j = PEEK(IIF(p = 1, 56320, 56321))     && the joystick: a bit is 0 when it is pressed
         IF j >= 128
            j = j - 128
         ENDIF
         IF j >= 96 .AND. j < 127
            IF j < 112
               fire = .T.
               j = j + 16
            ENDIF
            IF j < 120
               dx = 6
               j = j + 8
            ENDIF
            IF j < 124
               dx = -6
            ENDIF
         ENDIF
         IF p = 1 .AND. k <> 64                 && or the keys: A, D and the space bar, or the cursor keys
            IF k = 60
               fire = .T.
            ELSEIF k = 10
               dx = -6
            ELSEIF k = 18
               dx = 6
            ELSEIF k = 2
               dx = IIF(PEEK(653) = 1, -6, 6)
            ENDIF
         ENDIF
      ENDIF
      IF dx <> 0
         x = x + dx
         IF x >= 0 .AND. x <= 144
            gx[p] = x
            POKE(53246 + p * 2, x + 32)
         ENDIF
      ENDIF
      IF by[p] > 0
         by[p] = by[p] - 12
         c = bc[p]
         IF y[c] > 0 .AND. by[p] <= y[c] + 8    && hit
            o = 3 - p
            j = l[c]
            DO Column WITH (col[c]), .F.
            y[c] = 0
            by[p] = 0
            i = AT(j, need[p])
            IF i > 0
               need[p] = LEFT(need[p], i - 1) + SUBSTR(need[p], i + 1)
               have[p] = have[p] + j
               _pts[p] = _pts[p] + ASC(j) - 64
               DO Blip WITH 12
               DO Block WITH p, (have[p])
               IF p = 1 .AND. _level = 1 .AND. .NOT. j $ need[1]
                  FOR i = 1 TO 10               && the others with this letter aren't yellow any more
                     IF y[i] > 0 .AND. l[i] == j
                        DO Column WITH (col[i]), .F.
                     ENDIF
                  NEXT
               ENDIF
               IF EMPTY(need[p])
                  _win = p
               ENDIF
            ELSEIF _level = 2 .AND. j $ have[o] && the other one loses this letter
               i = AT(j, have[o])
               have[o] = LEFT(have[o], i - 1) + SUBSTR(have[o], i + 1)
               need[o] = need[o] + j
               _pts[p] = _pts[p] + ASC(j) - 64
               DO Blip WITH 60
               DO Block WITH o, (have[o])
               DO Points WITH p
            ENDIF
         ELSEIF by[p] < 2
            by[p] = 0
         ENDIF
         POKE(53251 + p * 2, IIF(by[p] = 0, 0, by[p] + 50))
      ELSEIF fire
         i = 1                                  && above which column is the gun
         DO WHILE x > 8
            x = x - 16
            i = i + 1
         ENDDO
         bc[p] = i
         by[p] = 162
         POKE(53250 + p * 2, gx[p] + 32)
         POKE(53251 + p * 2, 212)
      ENDIF
   NEXT
ENDDO
POKE(53269, 0)
IF _win > 0
   _pts[_win] = _pts[_win] + 100 + INT((SECONDS() - start) / 10)
   _won = _won + STR(_win, 1)
ENDIF
CLEAR TYPEAHEAD
RETURN

* Make a column empty, and give it the colour for the next letter. (GLIDE() draws a letter there again if y[] isn't 0)
PROCEDURE Column(c, yellow)
IF yellow
   SET COLOR TO GR+/N
ELSE
   SET COLOR TO W/N
ENDIF
@ 0, c CLEAR TO 23, c + 1
RETURN

* A short sound that ends by itself
PROCEDURE Blip(f)
POKE(54276, 16)
POKE(54273, f)
POKE(54276, 17)
RETURN

* The letters that player p has, in their places in the word
PROCEDURE Block(p, s)
LOCAL i, c, at
FOR i = 1 TO LEN(_word)
   c = SUBSTR(_word, i, 1)
   at = AT(c, s)
   IF at > 0
      s = LEFT(s, at - 1) + SUBSTR(s, at + 1)
      IF p = 1
         SET COLOR TO N/R+
      ELSE
         SET COLOR TO N/BG
      ENDIF
      @ p * 5 + 4, 44 + i * 4 SAY " " + c
   ELSE
      SET COLOR TO N/N+
      @ p * 5 + 4, 44 + i * 4 SAY "  "
   ENDIF
NEXT
DO Points WITH p
RETURN

* The points stand in the bar of the player
PROCEDURE Points(p)
IF p = 1
   SET COLOR TO W+/R
ELSE
   SET COLOR TO N/BG
ENDIF
@ p * 5 + 2, 70 SAY STR(_pts[p], 6)
RETURN

FUNCTION Who(p)
RETURN IIF(p = 1, "Player 1", IIF(_players = 1, "The computer", "Player 2"))

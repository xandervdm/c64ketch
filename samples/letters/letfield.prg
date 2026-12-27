* A word for this round, and the screen for it
PROCEDURE LetField
* It shows: drawing with coloured blocks. SET COLOR and @ ... CLEAR TO give a part of the screen a colour
LOCAL i, x
_word = _words[_round]
SET COLOR TO W/N, N/W, N
CLEAR
FOR i = 1 TO 24                                 && stars, only between the columns where the letters fall
   @ RANDOM(22) - 1, RANDOM(9) * 4 + 2 SAY IIF(i % 4 = 0, " *", " .")
NEXT
SET COLOR TO N/B+                               && the walls, and the ground
@ 0, 0 CLEAR TO 23, 1
@ 0, 44 CLEAR TO 23, 45
SET COLOR TO N/G
@ 24, 0 CLEAR TO 24, 45
FOR i = 1 TO LEN(_word)                         && the word in big blocks, as on the first screen
   DO CASE
   CASE i = 1 .OR. i = 8
      SET COLOR TO N/R+
   CASE i = 2
      SET COLOR TO N/GR+
   CASE i = 3
      SET COLOR TO N/G+
   CASE i = 4
      SET COLOR TO N/BG
   CASE i = 5
      SET COLOR TO W+/B+
   CASE i = 6
      SET COLOR TO W+/RB
   OTHERWISE
      SET COLOR TO N/W+
   ENDCASE
   x = 44 + i * 4
   @ 2, x CLEAR TO 4, x + 3
   @ 3, x SAY " " + SUBSTR(_word, i, 1)
NEXT
SET COLOR TO W+/R
@ 7, 48 CLEAR TO 7, 77
@ 7, 49 SAY Who(1)
SET COLOR TO N/BG
@ 12, 48 CLEAR TO 12, 77
@ 12, 49 SAY Who(2)
DO Block WITH 1, ""
DO Block WITH 2, ""
SET COLOR TO W+/N
@ 17, 48 SAY "Round"
DO Rounds                                       && a block for each round: rounds.prg
SET COLOR TO GR+/N
@ 19, 48 SAY "Level " + STR(_level, 1) + "      Best of today " + LTRIM(STR(_high))
SET COLOR TO W/N
@ 23, 48 SAY "RUN/STOP: end the game"
SET COLOR TO GR+/N
@ 11, 12 SAY "Ready? Press a key"
INKEY(0)
@ 11, 12 SAY SPACE(18)
RETURN

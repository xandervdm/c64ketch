* The end of a round: a banner for who has the word
PROCEDURE LetRound
* It shows: a short animation. Six times the same banner in another colour, each time with a higher sound
LOCAL i, u, s
s = Who(_win) + " has the word!"
SET COLOR TO W/N
@ 0, 2 CLEAR TO 23, 43
FOR i = 1 TO 6
   IF i % 2 = 0
      SET COLOR TO N/GR+
   ELSEIF _win = 1
      SET COLOR TO W+/R
   ELSE
      SET COLOR TO N/BG
   ENDIF
   @ 8, 4 CLEAR TO 12, 41
   @ 10, 22 - INT(LEN(s) / 2) SAY s
   SOUND(IIF(_win = 1 .OR. _players = 2, 300 + i * 90, 660 - i * 75), 13)
   u = SECONDS() + 0.15
   DO WHILE SECONDS() < u
   ENDDO
NEXT
DO Points WITH _win
DO Rounds
SET COLOR TO W+/N
@ 15, 10 SAY "100 points for the word"
SET COLOR TO GR+/N
@ 18, 10 SAY IIF(_round < _rounds, "RETURN: the next word", "RETURN: who has won?")
DO WHILE INKEY(0) <> 13
ENDDO
RETURN

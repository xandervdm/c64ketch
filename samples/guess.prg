* Guess the number: a small game with RANDOM(), colours, sound, and F1 for a hint (SET KEY)
PARAMETERS back                         && the program that started this one, if there is one: see menu.prg
LOCAL secret, guess, turns, again := .T.
PRIVATE low, high                       && Hint can see these
SET KEY 28 TO Hint
DO WHILE again
   secret = RANDOM(100)
   low = 1
   high = 100
   turns = 0
   guess = 0
   SET COLOR TO W+/B
   CLEAR
   SET COLOR TO GR+/B
   @ 0, 0 TO 2, 79
   @ 1, 3 SAY "GUESS THE NUMBER"
   SET COLOR TO W+/B
   @ 5, 10 SAY "I have a number from 1 to 100 in mind."
   @ 23, 10 SAY "F1: a hint. RUN/STOP: give up"
   DO WHILE guess <> secret
      guess = 0
      @ 7, 10 SAY "Your guess" GET guess PICTURE "999" RANGE 1, 100
      READ
      IF LASTKEY() = 27
         EXIT
      ENDIF
      turns = turns + 1
      @ 9 + turns % 10, 10 CLEAR TO 9 + turns % 10, 60
      DO CASE
      CASE guess < secret
         @ 9 + turns % 10, 10 SAY LTRIM(STR(guess)) + " is too low"
         low = MAX(low, guess + 1)
      CASE guess > secret
         @ 9 + turns % 10, 10 SAY LTRIM(STR(guess)) + " is too high"
         high = MIN(high, guess - 1)
      ENDCASE
   ENDDO
   @ 21, 10 CLEAR TO 21, 79
   IF guess = secret
      SET COLOR TO G+/B
      @ 21, 10 SAY "Yes! In " + LTRIM(STR(turns)) + " turns."
      TONE(523, 2)
      TONE(659, 2)
      TONE(784, 4)
   ELSE
      SET COLOR TO R+/B
      @ 21, 10 SAY "It was " + LTRIM(STR(secret)) + "."
   ENDIF
   SET COLOR TO W+/B
   WAIT " Again (Y/N)?" TO key
   again = UPPER(key) = "Y"
ENDDO
IF PCOUNT() > 0
   RUN (back)
ENDIF

PROCEDURE Hint
@ 21, 10 CLEAR TO 21, 79
@ 21, 10 SAY "It is from " + LTRIM(STR(low)) + " to " + LTRIM(STR(high)) + ". Try the middle."
RETURN

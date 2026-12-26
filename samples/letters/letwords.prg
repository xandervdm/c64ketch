* Five words for this game. All at once: opening a table for each round would take a 1541 long
PROCEDURE LetWords
LOCAL i, k, w
USE words
FOR i = 1 TO _rounds
   _words[i] = ""
   FOR k = 1 TO 10                              && another one if it is there already
      GO RANDOM(LASTREC())
      w = LEFT(UPPER(TRIM(word)), 8)
      IF .NOT. EMPTY(w) .AND. ASCAN(_words, w) = 0
         EXIT
      ENDIF
   NEXT
   _words[i] = w
NEXT
USE
RETURN

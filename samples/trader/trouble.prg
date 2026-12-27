* Something happens at sea
PROCEDURE Trouble
PARAMETERS _sx, _sy                              && where the ship is: Tell() sees them too
* t from 1 to 10 decides what happens: 1 to 3 a storm, 4 to 6 pirates, 7 no wind, 8 and 9 an empty ship, 10 people in a boat
LOCAL t := RANDOM(10), g, n, k, luck := RANDOM(100)
DO CASE
CASE t <= 3
   FOR n = 1 TO 6
      DO Note WITH 60 + RANDOM(180), 6 + RANDOM(10), "N"
   NEXT
   n = 6 + RANDOM(20)
   _hull = MAX(_hull - n, 0)
   IF _hull = 0
      _over = 2
      DO Tell WITH "A storm! The ship was too weak. It goes down with everything on board."
      RETURN
   ENDIF
   g = RANDOM(6)
   IF _has[g] > 3 .AND. luck < 40
      k = INT(_has[g] / 3)
      _has[g] = _has[g] - k
      DO Tell WITH "A storm! The ship loses " + LTRIM(STR(n)) + "%, and " + LTRIM(STR(k)) + " " + LOWER(_good[g]) + " go overboard."
   ELSE
      DO Tell WITH "A storm! The ship loses " + LTRIM(STR(n)) + "%."
   ENDIF
CASE t <= 6
   DO Note WITH 300, 12, "S"
   DO Note WITH 210, 20, "S"
   DO Say WITH "Pirates! (F)ight, try to (E)scape, or (P)ay them " + Gold(INT(_cash / 4)) + "?"
   k = Key("FEP")
   IF k = "P" .OR. k = " "
      _cash = _cash - INT(_cash / 4)
      DO Tell WITH "They take the gold, and wish you a good voyage."
   ELSEIF k = "F"
      FOR n = 1 TO 3
         DO Note WITH 120, 10, "N"
      NEXT
      IF luck <= 30 + _guns * 15
         n = 100 + RANDOM(100) * INT(_hold / 20)
         _cash = _cash + n
         DO Tell WITH "You win! There were " + Gold(n) + " gold on their ship."
      ELSE
         n = 10 + RANDOM(20)
         _hull = MAX(_hull - n, 5)
         _cash = INT(_cash / 2)
         DO Tell WITH "They are too strong. They take half of your gold, and the ship loses " + LTRIM(STR(n)) + "%."
      ENDIF
   ELSEIF luck <= 60
      DO Tell WITH "Your ship is faster. They give up."
   ELSE
      n = 0
      FOR g = 1 TO 6
         k = INT(_has[g] / 2)
         n = n + k
         _has[g] = _has[g] - k
      NEXT
      DO Tell WITH "They catch you, and take half of your cargo: " + LTRIM(STR(n)) + "."
   ENDIF
CASE t <= 7
   _day = _day + 2
   DO Tell WITH "No wind at all. You lose two days."
CASE t <= 9
   g = RANDOM(6)
   n = MIN(_hold - Load(), 2 + RANDOM(INT(_hold / 8)))
   IF n > 0
      _paid[g] = ROUND(_paid[g] * _has[g] / (_has[g] + n), 0)
      _has[g] = _has[g] + n
      DO Note WITH 750, 8, "T"
      DO Tell WITH "An empty ship drifts by. You find " + LTRIM(STR(n)) + " " + LOWER(_good[g]) + "."
   ELSE
      DO Tell WITH "An empty ship drifts by, but your hold is full."
   ENDIF
OTHERWISE
   n = 50 + RANDOM(20) * INT(_hold / 4)
   _cash = _cash + n
   DO Note WITH 750, 8, "T"
   DO Tell WITH "You save people from a small boat. They give you " + Gold(n) + " gold."
ENDCASE
RETURN

* Say it, and wait for a key; the ship is on the screen meanwhile
PROCEDURE Tell(s)
DO Bar WITH "At sea"
@ 23, 0 CLEAR
SET COLOR TO GR+/B
@ 23, 2 SAY s
SET COLOR TO W+/B
@ 24, 2 SAY "Press RETURN"
DO Ship WITH _sx, _sy, 1
DO WHILE INKEY(0) <> 13
ENDDO
SPRITE(0)
RETURN

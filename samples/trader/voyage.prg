* The map: choose a harbour, and sail there
PROCEDURE Voyage
LOCAL i, k, d, n, s, x, y, vx, vy, dest, trouble, u, l
SET COLOR TO W+/B, N/W, B
CLEAR
DO Bar WITH "Where to?"
SET COLOR TO W+/G                               && the land: line, first and last column of every strip
l = "020027030023040005050003060003023449033253025879035679046479057679121029130633141027151621114863124467135059156879166279176679187479183445192849202453213043"
FOR i = 1 TO LEN(l) STEP 6
   @ VAL(SUBSTR(l, i, 2)), VAL(SUBSTR(l, i + 2, 2)) CLEAR TO VAL(SUBSTR(l, i, 2)), VAL(SUBSTR(l, i + 4, 2))
NEXT
SET COLOR TO W+/B
FOR i = 1 TO 7
   @ _y[i], _x[i] SAY STR(i, 1) + " " + _town[i]
   IF i <> _port
      @ _y[i] + 1, _x[i] + 2 SAY LTRIM(STR(Days(_port, i))) + " days"
   ENDIF
NEXT
DO Say WITH "You are in " + _town[_port] + ". Which harbour, 1 to 7? RUN/STOP: stay here"
x = _x[_port] * 4 - 4
y = _y[_port] * 8 - 18
DO Ship WITH x, y, 1
DO WHILE .T.
   dest = VAL(Key("1234567"))
   IF dest = 0
      SPRITE(0)
      RETURN
   ENDIF
   IF dest <> _port
      EXIT
   ENDIF
ENDDO
* vx and vy: how many points it is to the other harbour. The ship goes there in n steps, 12 for each day
d = Days(_port, dest)
vx = (_x[dest] - _x[_port]) * 4
vy = (_y[dest] - _y[_port]) * 8
DO ShipData WITH IIF(vx < 0, 2, 1)
trouble = IIF(RANDOM(100) <= 60, RANDOM(d), 0)
DO Say WITH "To " + _town[dest]
DO Ship WITH x, y, 1
n = d * 12
FOR i = 1 TO n
   u = SECONDS() + 0.04
   DO Ship WITH MAX(x + vx * i / n, 0), y + vy * i / n + IIF(i % 6 < 3, 0, 1), 1
   IF i % 12 = 0
      _day = _day + 1
      DO Bar WITH "At sea"
      IF i / 12 = trouble
         SPRITE(0)
         DO Trouble WITH (x + vx * i / n), (y + vy * i / n)
         IF _over > 0
            RETURN
         ENDIF
         DO Say WITH "To " + _town[dest]
      ENDIF
   ENDIF
   DO WHILE SECONDS() < u
   ENDDO
NEXT
_debt = ROUND(_debt * (1 + d * 0.003), 0)
IF _newsp = _port
   _newsp = 0                                   && you have been there
ENDIF
_port = dest
DO Prices
IF _newsp = 0 .AND. RANDOM(3) = 1               && somebody in the harbour has news
   DO WHILE _newsp = 0 .OR. _newsp = _port
      _newsp = RANDOM(7)
   ENDDO
   _newsg = RANDOM(6)
ENDIF
DO Note WITH 510, 8, "T"
DO Note WITH 645, 8, "T"
DO Note WITH 765, 14, "T"
SPRITE(0)
IF _day >= _last
   _over = 1
ENDIF
RETURN

* How many days it takes from one harbour to another
FUNCTION Days(a, b)
LOCAL h := ABS(_x[a] - _x[b]) * 4, v := ABS(_y[a] - _y[b]) * 8
RETURN INT((MAX(h, v) + MIN(h, v) / 2) / 32) + 1

* SEVEN HARBOURS: buy, sail and sell for 180 days. A game in C64 Ketch, with a sprite for the ship, colours and sound.
* This file is always in memory: the ship, the sounds, the bar at the top. The other files are loaded when they are needed.
* While the drive works Ketch switches the sprites off. So a routine that shows the ship calls nothing but what is in this file.
* It shows: a game that waits for the player, in small files. Names and numbers stand in long texts, and SUBSTR() takes them out: that is shorter than a line for each
PARAMETERS back
LOCAL i, k
PUBLIC _day, _last, _port, _cash, _debt, _hold, _hull, _guns, _newsp, _newsg, _over, _dir
DECLARE _town[7], _x[7], _y[7], _good[6], _base[6], _has[6], _price[6], _paid[6]
_last = 180
_dir = 0
FOR i = 1 TO 7                                  && the names, and where they are on the map: column and line
   _town[i] = TRIM(SUBSTR("Port Ashby Coral Bay  Fort LindenSaltmarsh  Kingsmouth Palm Cove  Whitecliff ", i * 11 - 10, 11))
   _x[i] = VAL(SUBSTR("08346220466436", i * 2 - 1, 2))
   _y[i] = VAL(SUBSTR("04040510091316", i * 2 - 1, 2))
NEXT
FOR i = 1 TO 6
   _good[i] = TRIM(SUBSTR("Grain Salt  TimberCloth Tea   Spice ", i * 6 - 5, 6))
   _base[i] = VAL(SUBSTR("010015024038060100", i * 3 - 2, 3))
NEXT
* The game: the title, then one harbour after another until _over tells that it has ended
SET CURSOR OFF
DO WHILE .T.
   k = Title()
   IF k = "L"
      EXIT
   ENDIF
   IF k $ "HB"
      LOOP
   ENDIF
   IF k = "N"
      _day = 1
      _port = 1
      _cash = 1000
      _debt = 1000
      _hold = 40
      _hull = 100
      _guns = 0
      _newsp = 0
      _newsg = 0
      FOR i = 1 TO 6
         _has[i] = 0
         _paid[i] = 0
      NEXT
      DO Prices
   ENDIF
   _over = 0                                    && 1: the time is up, 2: the ship is lost, 3: kept for later
   DO WHILE _over = 0
      DO Harbour
   ENDDO
   IF _over < 3
      DO TheEnd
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

* What everything costs in this harbour. Every harbour has goods that are always cheap or dear there
PROCEDURE Prices
LOCAL g, f
FOR g = 1 TO 6
   f = VAL(SUBSTR("258614713592841937369258697143925781184369", _port * 6 - 6 + g, 1))
   f = ROUND(_base[g] * (65 + f * 8) / 100 * (80 + RANDOM(40)) / 100, 0)
   IF _newsp = _port .AND. _newsg = g
      f = f * 2
   ENDIF
   _price[g] = MAX(f, 2)
NEXT
RETURN

* The number of things on board
FUNCTION Load()
LOCAL g, n := 0
FOR g = 1 TO 6
   n = n + _has[g]
NEXT
RETURN n

* An amount of gold, without blanks in front
FUNCTION Gold(n)
RETURN LTRIM(TRANSFORM(n, "99,999,999"))

* The bar at the top
PROCEDURE Bar(s)
SET COLOR TO B/W
@ 0, 0 CLEAR TO 0, 79
@ 0, 2 SAY s
@ 0, 24 SAY "Day " + LTRIM(STR(_day)) + " of " + LTRIM(STR(_last))
@ 0, 40 SAY "Gold " + Gold(_cash)
@ 0, 56 SAY "Hold " + LTRIM(STR(Load())) + "/" + LTRIM(STR(_hold))
@ 0, 70 SAY "Ship " + LTRIM(STR(_hull)) + "%"
SET COLOR TO W+/B
RETURN

* A line at the bottom
PROCEDURE Say(s)
@ 23, 0 CLEAR
@ 23, 2 SAY s
RETURN

* Wait for one of these keys. RUN/STOP gives a blank
FUNCTION Key(keys)
LOCAL k
DO WHILE .T.
   k = INKEY(0)
   IF k = 27
      RETURN " "
   ENDIF
   IF UPPER(CHR(k)) $ keys
      RETURN UPPER(CHR(k))
   ENDIF
ENDDO

* Ask for a number; the first value is what is filled in. RUN/STOP: 0
FUNCTION Number(s, v, most)
DO Say WITH s
SET CURSOR ON
@ 23, LEN(s) + 4 GET v PICTURE "@K 9999999" RANGE 0, most
READ
SET CURSOR OFF
RETURN IIF(LASTKEY() = 27, 0, v)

* The ship to a point of the screen, 0 to 319 and 0 to 199. It is two sprites: the hull in brown and the sails in white.
* size: 2 is twice as wide and high
PROCEDURE Ship(x, y, size)
SPRITE(1, x, y, 9, 1, size)
SPRITE(2, x, y, 1, 2, size)
RETURN

* A sound, and wait until it is over: how high, how long in 1/60 second, and the wave: "T" soft, "S" sharp, "N" noise
PROCEDURE Note(f, ticks, wave)
LOCAL u := SECONDS() + ticks / 60
SOUND(f, INT(ticks / 3) + 3, wave)
DO WHILE SECONDS() < u
ENDDO
RETURN

* SEVEN HARBOURS: buy, sail and sell for 180 days. A game in C64 Ketch, with a sprite for the ship, colours and sound.
* This file is always in memory: the ship, the sounds, the bar at the top. The other files are loaded when they are needed.
* The sprite must be off while the drive works: with it the KERNAL can miss bits. So it is only on while a routine
* waits for a key or sails, and that routine calls nothing but what is in this file.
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

* The ship: two sprites, the hull in brown and the sails in white. big: twice as wide and high
PROCEDURE ShipOn(big)
POKE(53240, 253)                                && where the pictures are: 253 * 64 + 49152 = $FF40
POKE(53241, 254)
POKE(53287, 9)
POKE(53288, 1)
POKE(53271, IIF(big, 3, 0))
POKE(53277, IIF(big, 3, 0))
POKE(53275, 0)
POKE(53276, 0)
POKE(53269, 3)
RETURN

PROCEDURE ShipOff
POKE(53269, 0)
RETURN

* The ship to a point of the screen, 0 to 319 and 0 to 199. (px, not x = x + 24: DO hands over the variable itself,
* and that would move the x of the caller)
PROCEDURE ShipTo(x, y)
LOCAL px := x + 24, h := 0
IF px > 255
   px = px - 256
   h = 3
ENDIF
POKE(53248, px)
POKE(53250, px)
POKE(53249, y + 50)
POKE(53251, y + 50)
POKE(53264, h)
RETURN

* A sound: how high, how long in 1/60 second, and the wave: 16 a triangle, 32 a saw, 128 noise
PROCEDURE Sound(f, ticks, wave)
LOCAL u := SECONDS() + ticks / 60
POKE(54296, 12)
POKE(54277, 9)
POKE(54278, 160)
POKE(54272, 0)
POKE(54273, f)
POKE(54276, wave + 1)
DO WHILE SECONDS() < u
ENDDO
POKE(54276, wave)
RETURN

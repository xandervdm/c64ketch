* In a harbour: the market, and what you can do
PROCEDURE Harbour
* g: which goods, n: how many; why: what the player is told if something is not possible
LOCAL g, k, n, w, why := ""
DO ShipData WITH 1
SET COLOR TO W+/B, N/W, B
CLEAR
DO Bar WITH _town[_port]
SET COLOR TO W+/BG                              && the water, with the ship at the quay
@ 19, 0 CLEAR TO 21, 79
@ 20, 6 SAY "~~   ~    ~~     ~   ~~    ~     ~~    ~   ~     ~~   ~    ~~"
SET COLOR TO N/GR
@ 18, 58 CLEAR TO 21, 79
SET COLOR TO N/R                                && two houses
@ 15, 64 CLEAR TO 15, 67
@ 15, 72 CLEAR TO 15, 77
SET COLOR TO B/W
@ 16, 64 CLEAR TO 17, 67
@ 16, 72 CLEAR TO 17, 77
@ 16, 72 SAY " #  # "
@ 17, 64 SAY " ## "
SET COLOR TO GR+/B
@ 2, 4 SAY "The market          Price     On board    Paid"
SET COLOR TO W+/B
@ 4, 56 SAY "(B)uy"
@ 5, 56 SAY "(S)ell"
@ 6, 56 SAY "(T)o sea"
@ 7, 56 SAY "(Y)ard"
IF _port = 1 .OR. _port = 5
   @ 8, 56 SAY "(M)oney: the bank"
ENDIF
@ 10, 56 SAY "(K)eep for later"
@ 11, 56 SAY "(E)nd the voyage"
IF _debt > 0
   @ 13, 4 SAY "You owe the bank " + Gold(_debt)
ENDIF
IF _newsp > 0
   SET COLOR TO GR+/B
   @ 15, 4 SAY IIF(_newsp = _port, "They need ", _town[_newsp] + " needs ") + LOWER(_good[_newsg]) + " badly, and pays twice as much!"
   SET COLOR TO W+/B
ENDIF
DO WHILE _over = 0
   FOR g = 1 TO 6
      @ 3 + g, 4 SAY STR(g, 1) + "  " + LEFT(_good[g] + SPACE(10), 10) + STR(_price[g], 12) + STR(_has[g], 13) + IIF(_has[g] > 0, STR(_paid[g], 8), SPACE(8))
   NEXT
   DO Bar WITH _town[_port]
   DO Say WITH IIF(EMPTY(why), "Press the letter in brackets", why)
   why = ""
   DO Ship WITH 170, 128, 2
   k = Key("BSTYMKE")
   IF .NOT. k $ "BS"
      SPRITE(0)
   ENDIF
   DO CASE
   CASE k = "B" .OR. k = "S"
      DO Say WITH IIF(k = "B", "Buy", "Sell") + " which one, 1 to 6?"
      g = VAL(Key("123456"))
      SPRITE(0)
      IF g > 0
         IF k = "B"
            w = MIN(_hold - Load(), INT(_cash / _price[g])) && what fits, and what can be paid
            IF Load() >= _hold
               why = "Your hold is full. Sell something first, or buy a bigger ship in the yard."
            ELSEIF w = 0
               why = "You don't have enough gold for " + LOWER(_good[g]) + "."
            ENDIF
            n = IIF(w > 0, Number("How many " + LOWER(_good[g]) + "? You can have " + LTRIM(STR(w)), w, w), 0)
            IF n > 0
               * What they cost on average, to see later if a price is good
               _paid[g] = ROUND((_paid[g] * _has[g] + _price[g] * n) / (_has[g] + n), 0)
            ENDIF
         ELSE
            n = IIF(_has[g] > 0, Number("How many " + LOWER(_good[g]) + "? You have " + LTRIM(STR(_has[g])), _has[g], _has[g]), 0)
            n = 0 - n
            IF _has[g] = 0
               why = "You have no " + LOWER(_good[g]) + " on board."
            ENDIF
         ENDIF
         IF n = 0
            IF .NOT. EMPTY(why)
               DO Note WITH 75, 8, "S"
            ENDIF
         ELSE
            _has[g] = _has[g] + n
            _cash = _cash - n * _price[g]
            DO Note WITH 600, 3, "T"
            DO Note WITH 900, 5, "T"
         ENDIF
      ENDIF
   CASE k = "T"
      DO Voyage
      RETURN
   CASE k = "Y"
      DO Yard
      RETURN
   CASE k = "M" .AND. (_port = 1 .OR. _port = 5)
      DO Bank
      RETURN
   CASE k = "K"
      DO KeepIt
      RETURN
   CASE k = "E"
      DO Say WITH "End the voyage now, and count your gold (Y/N)?"
      IF Key("YN") = "Y"
         _over = 1
      ENDIF
   ENDCASE
ENDDO
RETURN

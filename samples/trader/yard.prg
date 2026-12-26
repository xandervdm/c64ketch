* The yard: repairs, guns, and a bigger ship
PROCEDURE Yard
LOCAL k, fix, new, cost, old, why := ""
DO WHILE .T.
   fix = INT((100 - _hull) * _hold / 10)
   new = IIF(_hold = 40, 70, IIF(_hold = 70, 110, 160))
   cost = IIF(new = 70, 4000, IIF(new = 110, 10000, 20000))
   old = _hold * 15                             && what they give for your ship
   CLEAR
   DO Bar WITH "The yard"
   @ 4, 10 SAY "(R)epair the ship: " + IIF(fix = 0, "it is as good as new", Gold(fix) + " gold")
   @ 6, 10 SAY "(G)un: " + IIF(_guns = 4, "you have four, more don't fit", "500 gold. You have " + LTRIM(STR(_guns)))
   IF _hold < 160
      @ 8, 10 SAY "(N)ew ship for " + LTRIM(STR(new)) + ": " + Gold(cost - old) + " gold, and your old one"
   ENDIF
   DO Say WITH why + "Press the letter in brackets. RUN/STOP: leave"
   why = ""
   k = Key("RGN")
   DO CASE
   CASE k = " "
      RETURN
   CASE k = "R" .AND. fix > 0 .AND. _cash > 0
      IF _cash < fix                            && as much as you can pay
         _hull = _hull + INT(_cash * 10 / _hold)
         _cash = 0
      ELSE
         _cash = _cash - fix
         _hull = 100
      ENDIF
      DO Sound WITH 25, 5, 32
      DO Sound WITH 25, 5, 32
   CASE k = "G" .AND. _guns < 4 .AND. _cash >= 500
      _cash = _cash - 500
      _guns = _guns + 1
      DO Sound WITH 8, 10, 128
   CASE k = "N" .AND. _hold < 160 .AND. _cash >= cost - old
      _cash = _cash - cost + old
      _hold = new
      _hull = 100
      DO Sound WITH 34, 8, 16
      DO Sound WITH 51, 14, 16
   OTHERWISE
      DO CASE
      CASE (k = "R" .AND. fix = 0) .OR. (k = "G" .AND. _guns = 4) .OR. (k = "N" .AND. _hold = 160)
         why = "No need for that. "
      OTHERWISE
         why = "Not enough gold. "
      ENDCASE
      DO Sound WITH 5, 8, 32
   ENDCASE
ENDDO

* Count everything
PROCEDURE TheEnd
LOCAL g, cargo := 0, ship := 0, all, who
SET COLOR TO W+/B, N/W, B
CLEAR
DO Bar WITH "The end"
IF _over = 1
   FOR g = 1 TO 6
      cargo = cargo + _has[g] * _price[g]
   NEXT
   ship = INT(_hold * 15 * _hull / 100)
   @ 3, 10 SAY IIF(_day >= _last, "The 180 days are over.", "You stop, after " + LTRIM(STR(_day)) + " days.")
ELSE
   _cash = INT(_cash / 10)
   @ 3, 10 SAY "You swim to the beach, with a tenth of your gold in your boots."
ENDIF
* What you have, without what you owe
all = _cash + cargo + ship - _debt
@ 5, 10 SAY "Gold    " + TRANSFORM(_cash, "99,999,999")
@ 6, 10 SAY "Cargo   " + TRANSFORM(cargo, "99,999,999")
@ 7, 10 SAY "Ship    " + TRANSFORM(ship, "99,999,999")
@ 8, 10 SAY "Debt    " + TRANSFORM(0 - _debt, "99,999,999")
@ 9, 18 TO 9, 27
SET COLOR TO GR+/B
@ 10, 10 SAY "Together" + TRANSFORM(all, "99,999,999")
SET COLOR TO W+/B
DO CASE
CASE all < 1000
   who = "You wash the deck of another captain's ship."
CASE all < 8000
   who = "You can live from it. A decent sailor!"
CASE all < 25000
   who = "A good merchant. People greet you in the street."
CASE all < 60000
   who = "A rich merchant, with a house on the hill."
CASE all < 120000
   who = "They call you the Prince of the Seven Harbours!"
OTHERWISE
   who = "You own the Seven Harbours, and everybody in them!"
ENDCASE
@ 13, 10 SAY who
FOR g = 1 TO 5
   DO Note WITH IIF(_over = 1, 450 + g * 75, 600 - g * 75), 8, "T"
NEXT
who = SPACE(20)
@ 16, 10 SAY "Your name" GET who
SET CURSOR ON
READ
SET CURSOR OFF
DO Best WITH TRIM(who), all
RETURN

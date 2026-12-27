* The voyage that keepit.prg has saved, back into the variables
PROCEDURE Restore
LOCAL g
USE voyage
_day = day
_port = port
_cash = cash
_debt = debt
_hold = hold
_hull = hull
_guns = guns
_newsp = newsp
_newsg = newsg
FOR g = 1 TO 6
   _has[g] = VAL(SUBSTR(has, g * 6 - 5, 6))
   _paid[g] = VAL(SUBSTR(paid, g * 6 - 5, 6))
   _price[g] = VAL(SUBSTR(price, g * 6 - 5, 6))
NEXT
USE
RETURN

* Keep the voyage in a table of one record. The cargo and what was paid are texts: six numbers of 6 places
PROCEDURE KeepIt
* The arrays go into one text each: a field can not be an array
LOCAL g, a := "", b := "", c := ""
DO Say WITH "Saving ..."
FOR g = 1 TO 6
   a = a + STR(_has[g], 6)
   b = b + STR(_paid[g], 6)
   c = c + STR(_price[g], 6)
NEXT
IF .NOT. FILE("voyage.dbf")
   CREATE TABLE voyage (day N(4), port N(1), cash N(9), debt N(9), hold N(4), hull N(3), guns N(1), newsp N(1), newsg N(1), has C(36), paid C(36), price C(36))
   APPEND BLANK
ELSE
   USE voyage
ENDIF
REPLACE day WITH _day, port WITH _port, cash WITH _cash, debt WITH _debt, hold WITH _hold, hull WITH _hull, guns WITH _guns, newsp WITH _newsp, newsg WITH _newsg
REPLACE has WITH a, paid WITH b, price WITH c
COMMIT
USE
_over = 3
RETURN

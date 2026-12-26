* CMONTH(date): the name of the month
* This is a part of C64 Ketch: the compiler adds it to a program that uses it.
FUNCTION CMonth(d)
RETURN IIF(EMPTY(d), "", TRIM(SUBSTR("January  February March    April    May      June     July     August   SeptemberOctober  November December", MONTH(d) * 9 - 8, 9)))

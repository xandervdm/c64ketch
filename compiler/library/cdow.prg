* CDOW(date): the name of the day
* This is a part of C64 Ketch: the compiler adds it to a program that uses it.
FUNCTION CDoW(d)
RETURN IIF(EMPTY(d), "", TRIM(SUBSTR("Sunday   Monday   Tuesday  WednesdayThursday Friday   Saturday", DOW(d) * 9 - 8, 9)))

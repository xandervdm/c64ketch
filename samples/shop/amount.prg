* A number that somebody else wrote: 1250.5, 1,250.50, 1.250,50, 12,50 or $12.50. More than most, or less than 0: then it is 0
FUNCTION Amount(t, most)
LOCAL comma, point, n
t = STRTRAN(STRTRAN(TRIM(t), "$", ""), " ", "")
comma = RAT(",", t)
point = RAT(".", t)
IF comma > point .AND. (point > 0 .OR. LEN(t) - comma <> 3)
   t = STRTRAN(STRTRAN(t, ".", ""), ",", ".")   && the comma is the decimal point
ELSE
   t = STRTRAN(t, ",", "")
ENDIF
n = IIF(LEN(t) > 9, 0, VAL(t))
RETURN IIF(n < 0 .OR. n > most, 0, n)

* SQRT(number): the square root, with 4 decimals; from 10,000 on with 2
* This is a part of C64 Ketch: the compiler adds it to a program that uses it.
FUNCTION SqRt(x)
LOCAL r, i
IF x <= 0
   RETURN 0
ENDIF
IF x >= 10000                           && else the numbers become too big
   RETURN ROUND(SqRt(x / 10000) * 100, 2)
ENDIF
r = IIF(x > 100, 30, IIF(x > 1, 3, 0.3))
FOR i = 1 TO 12
   r = ROUND((r + x / r) / 2, 4)
NEXT
RETURN r

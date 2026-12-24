* Many texts, so that the memory for them must be cleaned up many times
keep = "keep " + "me"
FOR j = 1 TO 20
   s = ""
   FOR i = 1 TO 200
      s = s + CHR(65 + i % 26)
   NEXT
NEXT
? LEN(s), s
? keep
a = UPPER(keep)
b = a
c = b + "!"
FOR i = 1 TO 500
   t = REPLICATE("x", 200)
NEXT
? a, b, c, LEN(t)
* The same beginning, two ends: none may change the other
a = "ab" + "cd"
b = a + "1"
c = a + "2"
d = c + c
a = a + a
? a, b, c, d
a = "end" + "  "
b = TRIM(a) + "!"
c = a + "?"
? b, c, a + "|"
? Rec(40)
QUIT

FUNCTION Rec
PARAMETERS n
RETURN IIF(n = 0, "end", "deep")

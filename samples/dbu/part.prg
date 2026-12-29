* Part n of a text with ; between the parts
FUNCTION Part(s, n)
LOCAL i
s = s + ";"
FOR i = 2 TO n
   s = SUBSTR(s, AT(";", s) + 1)
NEXT
RETURN LEFT(s, AT(";", s) - 1)

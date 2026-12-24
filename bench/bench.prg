* The speed of the engine. bench/bench.bas does the same in BASIC V2.
? "KETCH          seconds"
t = SECONDS()
FOR i = 1 TO 2000
NEXT
DO Show WITH "empty loop", t

t = SECONDS()
i = 0
s = 0
DO WHILE i < 1000
   i = i + 1
   s = s + i
ENDDO
DO Show WITH "adding up ", t

t = SECONDS()
s = 0
FOR i = 1 TO 500
   s = s + i * 1.15
NEXT
DO Show WITH "money     ", t

t = SECONDS()
n = 0
FOR i = 1 TO 1000
   IF i > 500 .AND. i <> 700
      n = n + 1
   ENDIF
NEXT
DO Show WITH "conditions", t

t = SECONDS()
FOR i = 1 TO 500
   s = Twice(i)
NEXT
DO Show WITH "functions ", t

t = SECONDS()
FOR j = 1 TO 5
   a = ""
   FOR i = 1 TO 200
      a = a + "x"
   NEXT
NEXT
DO Show WITH "joining   ", t

t = SECONDS()
n = 0
FOR i = 1 TO 500
   IF UPPER(SUBSTR("abcdefgh", 3, 4)) = "CD"
      n = n + 1
   ENDIF
NEXT
DO Show WITH "texts     ", t
QUIT

FUNCTION Twice
PARAMETERS n
RETURN n * 2

PROCEDURE Show
PARAMETERS name, start
? name, STR(SECONDS() - start, 7, 2)
RETURN

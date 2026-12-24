* Loops, conditions and procedures
FOR i = 1 TO 3
   ?? i
NEXT
?
FOR i = 10 TO 1 STEP -4
   ?? i
NEXT i
?
FOR i = 1 TO 2 STEP 0.5
   ?? i
NEXT
?
FOR i = 5 TO 1
   ? "never"
NEXT
n = 0
DO WHILE .T.
   n = n + 1
   IF n = 2
      LOOP
   ENDIF
   IF n > 4
      EXIT
   ENDIF
   ?? n
ENDDO
?
FOR n = 1 TO 6
   DO CASE
   CASE n = 1
      ?? "one "
   CASE n = 2 .OR. n = 3
      ?? "few "
   OTHERWISE
      IF n = 4
         ?? "four "
      ELSEIF n = 5
         ?? "five "
      ELSE
         ?? "many "
      ENDIF
   ENDCASE
NEXT
? Double(21), Fact(7), Fib(7)
x = 5
DO Add1 WITH x                    && by reference
? x
DO Add1 WITH (x)                  && by value
? x
y = Bump(x)                       && a function: by value
? x, y
y = Bump(@x)                      && with @: by reference
? x, y
name = "outer"
DO Inner
? name
? Made(), TYPEOF
PUBLIC g
? g
DO SetG
? g
? Args(), Args(1), Args(1, 2)
? Early(3), Early(-3)
? "long ", ;
  "line"
QUIT
? "never"

FUNCTION Double
PARAMETERS n
RETURN n * 2

FUNCTION Fact
PARAMETERS n
IF n < 2
   RETURN 1
ENDIF
RETURN n * Fact(n - 1)

FUNCTION Fib
PARAMETERS n
RETURN IIF(n < 2, n, Fib(n - 1) + Fib(n - 2))

PROCEDURE Add1
PARAMETERS v
v = v + 1
RETURN

FUNCTION Bump
PARAMETERS v
v = v * 10
RETURN v

PROCEDURE Inner
PRIVATE name
name = "inner"
? name
DO Deeper
? name
RETURN

PROCEDURE Deeper
? name                            && what the caller sees
name = "changed"
RETURN

FUNCTION Made
local1 = 5                        && private to this function
PUBLIC typeof
typeof = "public"
RETURN local1

PROCEDURE SetG
g = 42
RETURN

FUNCTION Args
PARAMETERS a, b
RETURN PCOUNT()

FUNCTION Early
PARAMETERS a
DO WHILE .T.
   IF a > 0
      RETURN "plus"
   ENDIF
   RETURN "minus"
ENDDO

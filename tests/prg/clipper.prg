* DISK: customer.dbf=samples/customer.dbf:5
* What Clipper does and Ketch did in another way, and what it takes without doing anything
PUBLIC clipper, other
? clipper, other
? MOD(17, 5), MOD(-3, 2), MOD(3, -2), MOD(-3, -2), MOD(-1, 3), MOD(2, -3), MOD(5.5, 2), -3 % 2
? ROUND(1250, -2), ROUND(1249.99, -2), ROUND(-1250, -2), ROUND(149, -3), ROUND(12.55, 1)
x = 1
DECLARE a[2]
a[1] = "text"
? TYPE("M->x"), TYPE("M->nothing"), TYPE("a[1]"), TYPE("a[2]"), TYPE("a"), TYPE("x")
? ISCOLOR(), INDEXEXT()
SET SCOREBOARD OFF
SET BELL ON
SET CONFIRM ON
SET ESCAPE ON
SET INTENSITY ON
SET TYPEAHEAD TO 0
SET EXCLUSIVE OFF
* END for every block, and words behind the end
n = 0
DO WHILE n < 2
   n = n + 1
END
IF n = 2
   DO CASE
   CASE n = 1
      ? "one"
   CASE n = 2
      ? "two"
   END
END
IF n = 5
ENDIF of the test
DO WHILE .F.
ENDDO, and this
DO CASE
CASE .T.
ENDCASE nothing
* M->
USE customer
city = "a variable"
M->city = M->city + "!"
? TRIM(city), M->city
STORE "x" TO M->city, y
? M->city, y
M->a[2] = 5
? M->a[2], a[2]
COUNT TO M->city
? M->city
? SetIt()

FUNCTION SetIt
LOCAL x := 7
M->x = 3
RETURN x * 10 + M->x

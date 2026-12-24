* LOCAL, STATIC, := and parameters behind the name
LOCAL b := 2, c := b + 1, t := "main"
PRIVATE x := 10, y
PUBLIC z := "all"
y := x * 2
? b, c, t, x, y, z

* the same names in a procedure are others
DO Other
? b, c, t, x

* recursion: each call has its own
? Fact(5), Fib(10)

* by value and by reference
? Twice(b), b
? Bump(@b), b
DO Swap WITH b, c
? b, c
DO Swap WITH x, c
? x, c
? Deep(@b), b

* missing and too many arguments
? Count3(), Count3(1), Count3(1, 2, 3, 4)

* STATIC keeps its value; its first value is calculated once
? Next(), Next(), Next()
? Other2(), Next()
FOR i = 1 TO 3
    DO Bare
NEXT

* a LOCAL hides a PRIVATE one of the caller, only here
x = 1
DO Hide
? x

* FOR with a LOCAL, also with STEP and down
? Sum(4), Down(3)

* texts, and the garbage collector
? Long(300)

* a PRIVATE of a LOCAL's procedure is seen by those it calls
DO Mixed

* STORE, and a date and a logical
DO Kinds

PROCEDURE Other
    LOCAL b, t := "other"
    b = 100
    c = 200
    ? b, c, t, x

FUNCTION Fact(n)
    LOCAL r
    IF n <= 1
        RETURN 1
    ENDIF
    r = Fact(n - 1)
    RETURN r * n

FUNCTION Fib(n)
    IF n < 2
        RETURN n
    ENDIF
    RETURN Fib(n - 1) + Fib(n - 2)

FUNCTION Twice(n)
    n = n * 2
    RETURN n

FUNCTION Bump( n )            && by reference
    n = n + 1
    n = n + 1.5
    RETURN n

PROCEDURE Swap(p, q)
    LOCAL h := p
    p := q
    q := h

FUNCTION Deep(n)
    RETURN Bump(@n) + n

FUNCTION Count3(p, q, r)
    RETURN LTRIM(STR(PCOUNT()))

FUNCTION Next
    STATIC n := 5, name
    n = n + 1
    RETURN n

FUNCTION Other2
    STATIC n := 50
    n = n + 1
    RETURN n

PROCEDURE Bare
    STATIC n := 0
    LOCAL m := 0
    n = n + 1
    m = m + 1
    ?? n, m
    IF n = 3
        ?
    ENDIF

PROCEDURE Hide
    LOCAL x := 99
    x = x + 1
    ? x
    DO Show

PROCEDURE Show
    ? x

FUNCTION Sum(n)
    LOCAL i, s := 0
    FOR i := 1 TO n
        s = s + i
    NEXT i
    RETURN s

FUNCTION Down(n)
    LOCAL i, s := ""
    FOR i = n TO 0 STEP -1
        s = s + STR(i, 2)
    NEXT
    RETURN s

FUNCTION Long(n)
    LOCAL i, s, keep := REPLICATE("k", 5)
    FOR i = 1 TO n
        s = REPLICATE("ab", 100) + STR(i, 4)
    NEXT
    RETURN keep + SUBSTR(s, 199)

PROCEDURE Mixed
    LOCAL w := 1
    PRIVATE v := 2
    DO Reader
    ? w, v

PROCEDURE Reader
    LOCAL w := 7
    v = v + w

PROCEDURE Kinds
    LOCAL d := CTOD("25/12/2026"), l := .T., p, q
    STORE 8 TO p, q
    ? d, l, p, q

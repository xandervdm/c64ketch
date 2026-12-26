* What all programs of the shop use: SET PROCEDURE TO common. Always in memory
* Names of variables that live longer than a procedure begin with _, so that no field can hide them

* Every program begins with this. shop: the name of the business, if the program that started this one gave it: that saves
* opening a table, which takes seconds on a 1541
PROCEDURE Start(what, shop)
PUBLIC _shop, _what
_what = what
_shop = shop
IF EMPTY(_shop)
   USE settings
   _shop = TRIM(name)
   USE
ENDIF
SET COLOR TO W+/B, N/W, B
CLEAR
RETURN

* An empty screen with a bar at the top: the business, the name of this screen (or s) in the middle, and the date
PROCEDURE Title(s)
LOCAL t := IIF(EMPTY(s), _what, s), x
x = MAX(INT((80 - LEN(t)) / 2), LEN(_shop) + 5)
CLEAR
SET COLOR TO B/W
@ 0, 0 CLEAR TO 0, 79
@ 0, 2 SAY _shop
@ 0, x SAY LEFT(t, 66 - x)
@ 0, 68 SAY DATE()
SET COLOR TO W+/B
RETURN

* A line of text at the bottom
PROCEDURE Tell(s)
@ 23, 0 CLEAR
@ 23, 2 SAY s
RETURN

* The keys that can be used, in the two lines at the bottom
PROCEDURE Keys(s, t)
@ 23, 0 CLEAR
@ 23, 2 SAY s
@ 24, 2 SAY t
RETURN

* A message that must be read
PROCEDURE Warn(s)
@ 23, 0 CLEAR
SET COLOR TO GR+/B
@ 23, 2 SAY s + " Press RETURN."
SET COLOR TO W+/B
DO WHILE .NOT. (INKEY(0) = 13 .OR. LASTKEY() = 27)
ENDDO
RETURN

* A question at the bottom, and one of these keys; RUN/STOP gives a blank
FUNCTION Ask(s, keys)
LOCAL k := 0
DO Tell WITH s
DO WHILE .NOT. UPPER(CHR(k)) $ keys
   k = INKEY(0)
   IF k = 27
      RETURN " "
   ENDIF
ENDDO
RETURN UPPER(CHR(k))

* Ask for a text at the bottom. RUN/STOP gives an empty one
FUNCTION Line(s, size)
LOCAL v := SPACE(size)
DO Tell WITH s
@ 23, LEN(s) + 4 GET v
READ
RETURN IIF(LASTKEY() = 27, "", TRIM(LTRIM(v)))

* Open an index, or make it if it isn't there. (FILE() would load another part of the runtime)
PROCEDURE Order(index, field)
BEGIN SEQUENCE
   SET INDEX TO (index)
RECOVER
   INDEX ON UPPER(&field) TO (index)
END
GO TOP
RETURN

* Everything to the disk. If that doesn't work nothing is lost: the user can make room, and it is tried again
PROCEDURE Save(index)
LOCAL ok := .F., bad := .F.
DO WHILE .NOT. ok
   BEGIN SEQUENCE
      COMMIT
      ok = .T.
   RECOVER
      bad = .T.
      DO Warn WITH "NOT SAVED: " + MESSAGE() + "."
   END
ENDDO
IF bad .AND. .NOT. EMPTY(index)
   SET INDEX TO (index)                         && it is closed after such an error
ENDIF
RETURN

* The customers are in the order of their numbers in the file, and some can be missing: so it is here or a little before.
* No index may be in use: SET ORDER TO 0
PROCEDURE FindNo(n)
GO MAX(MIN(n, LASTREC()), 1)
DO WHILE number > n .AND. .NOT. BOF()
   SKIP -1
ENDDO
RETURN

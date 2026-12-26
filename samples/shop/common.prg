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

* An empty screen with a heading
PROCEDURE Title(s)
CLEAR
SET COLOR TO GR+/B
@ 0, 2 SAY _shop
@ 0, 70 SAY DATE()
@ 1, 0 TO 1, 79
@ 1, 4 SAY " " + _what + IIF(EMPTY(s), "", ": " + s) + " "
SET COLOR TO W+/B
RETURN

* A line of text at the bottom
PROCEDURE Tell(s)
@ 23, 0 CLEAR
@ 23, 2 SAY s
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

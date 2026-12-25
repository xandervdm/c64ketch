* KEYBOARD, SET KEY, UPDATED(), READVAR(), RAT(), RANDOM(), WAIT TO, ACCEPT, CLEAR TYPEAHEAD
LOCAL name := "Smith     ", low := 0, high := 0, n, c, i, good := .T.
PRIVATE city
? RAT("an", "banana"), AT("an", "banana"), RAT("x", "banana"), RAT("banana", "banana"), RAT("", "a")
KEYBOARD "ab" + CHR(13)
? INKEY(), INKEY(), INKEY()
KEYBOARD "x"
CLEAR TYPEAHEAD
KEYBOARD "y"
? INKEY()
KEYBOARD CHR(5) + CHR(24) + CHR(27) + CHR(28) + CHR(255) + "é"
? INKEY(), INKEY(), INKEY(), INKEY(), INKEY(), INKEY()
KEYBOARD "Q"
WAIT "Which? " TO c
? "[" + c + "]", LASTKEY()
? "[" + READVAR() + "]"
* F1 in a field: the procedure sees the name and what was typed, and can change it
city = "Paris     "
SET KEY 28 TO Help
SET KEY -1 TO Fill
KEYBOARD "Jo" + CHR(28) + "nes" + CHR(13) + "Ly" + CHR(255) + CHR(13)
@ 10, 5 GET name
@ 11, 5 GET city
READ
? name + "|", city + "|", UPDATED()
* A key that is no longer set does nothing
SET KEY 28 TO
KEYBOARD "A" + CHR(28)
@ 10, 5 GET name
READ
? name + "|", UPDATED(), LASTKEY()
KEYBOARD CHR(13)
@ 10, 5 GET name
READ
? UPDATED()
* Any key, a number, and a key in a menu and at WAIT
SET KEY ASC("#") TO Help
n = 5
KEYBOARD "12#3" + CHR(13)
@ 10, 5 GET n PICTURE "9999"
READ
? n
KEYBOARD "#" + CHR(24) + "#" + CHR(13)
@ 12, 5 PROMPT "One"
@ 13, 5 PROMPT "Two"
MENU TO i
? "chosen", i
KEYBOARD "##z"
WAIT ""
? "last", LASTKEY()
SET KEY 35 TO
* 1 to n, and both ends are seen
FOR i = 1 TO 300
   n = RANDOM(6)
   IF n < 1 .OR. n > 6 .OR. n <> INT(n)
      good = .F.
   ENDIF
   IF n = 1
      low = low + 1
   ENDIF
   IF n = 6
      high = high + 1
   ENDIF
NEXT
? good, low > 20 .AND. low < 90, high > 20 .AND. high < 90, RANDOM(1), RANDOM(0)
KEYBOARD "Kerikeri" + CHR(13)
ACCEPT "Town: " TO city
? "[" + city + "]", LEN(city)
SET CURSOR OFF
SET CURSOR ON
FOR i = 1 TO 24
   SET KEY i TO Help
NEXT
SET KEY 3 TO Fill
SET KEY 25 TO Help

PROCEDURE Help
PARAMETERS p, l, v
? "<help " + v + ">"
RETURN

PROCEDURE Fill
? "<fill>"
city = "London"
RETURN

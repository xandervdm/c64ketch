* SET COLOR TO &text or (text): the letters are only known while the program runs. The same as colour() in ketch.py
* This is a part of C64 Ketch: the compiler adds it to a program that uses it. The settings are at 2039 (settings[] in ketch.cpp)
FUNCTION _Color(s)
LOCAL i, p, part, text, get
s = _ColorCut(UPPER(s), " ")
text = 22                                       && white on blue, as at the start
get = 15                                        && black on light grey
IF LEN(s) = 0
   POKE(53280, 6)
ENDIF
FOR i = 1 TO 3
   p = AT(",", s)
   part = IIF(p = 0, s, LEFT(s, p - 1))
   s = IIF(p = 0, "", SUBSTR(s, p + 1))
   IF LEN(part) > 0
      DO CASE
      CASE i = 1
         text = _ColorPair(part)
      CASE i = 2
         get = _ColorPair(part)
      OTHERWISE
         POKE(53280, _ColorOne(part))
      ENDCASE
   ENDIF
NEXT
POKE(2044, text)
POKE(2045, get)
POKE(2046, 1)
RETURN 0

* text/background: the first * 16, and the second
FUNCTION _ColorPair(s)
LOCAL p := AT("/", s)
IF LEFT(s, 1) == "I"                            && turned round
   RETURN 15
ENDIF
RETURN _ColorOne(IIF(p = 0, s, LEFT(s, p - 1))) * 16 + IIF(p = 0, 0, _ColorOne(SUBSTR(s, p + 1)))

* The number of one colour. A letter that is none stops the program: "wrong type"
FUNCTION _ColorOne(s)
LOCAL p, bright := "+" $ s
s = _ColorCut(_ColorCut(s, "+"), "*")
p = AT("," + s + ",", ",N,,B,,G,,R,,W,,BG,GB,RB,BR,GR,RG,")
IF LEN(s) = 0 .OR. p = 0
   RETURN "not a colour"
ENDIF
p = INT((p + 2) / 3)
RETURN ASC(SUBSTR(IIF(bright, "KNMJACCDDGG", "@FEBOCCDDII"), p, 1)) - 64

* The text without this sign
FUNCTION _ColorCut(s, sign)
DO WHILE sign $ s
   s = LEFT(s, AT(sign, s) - 1) + SUBSTR(s, AT(sign, s) + 1)
ENDDO
RETURN s

* The first half of the translation of an expression in a text (see _eval.prg): it cuts the text in words and signs, for _transl.prg
* This is a part of C64 Ketch: the compiler adds it to a program that uses it
* What comes out, one after another:  n t d a: a name, a text, digits, alias->name, each with its length and itself   y f: .T. .F.
*    ! -: in front of a value   o: an operator, with how strong it binds and its instruction   F U: a function, its number, and how many values it wants
*    L R M A I: LEFT RIGHT MOD ALLTRIM IIF   ( ) [ ] ,   e: the end of a function without values
* Not right: _wrong. With check a name that isn't there gives _gone, and a function of the program _user
FUNCTION _Scan(s, check)
LOCAL i := 1, n := LEN(s), up := UPPER(s), out := "", c, k, j, t, value := .T., p, two
s = s + " "
up = up + " "
DO WHILE i <= n
   c = SUBSTR(up, i, 1)
   two = SUBSTR(up, i, 2)
   k = i
   i = i + 1
   p = 0
   DO CASE
   CASE c == " "
   CASE value .AND. c >= "0" .AND. c <= "9"
      DO WHILE SUBSTR(s, i, 1) $ "0123456789" .OR. (SUBSTR(s, i, 1) == "." .AND. SUBSTR(s, i + 1, 1) $ "0123456789")
         i = i + 1
      ENDDO
      out = out + "d" + CHR(i - k) + SUBSTR(s, k, i - k)
      value = .F.
   CASE value .AND. c $ ['"] + "["
      j = AT(IIF(c == "[", "]", c), SUBSTR(s, i))
      IF j = 0
         _wrong = .T.
         EXIT
      ENDIF
      out = out + "t" + CHR(j - 1) + SUBSTR(s, i, j - 1)
      i = i + j
      value = .F.
   CASE value .AND. (c == "_" .OR. (c >= "A" .AND. c <= "Z"))
      i = _ScWord(up, k)
      t = SUBSTR(up, k, i - k)
      DO WHILE i <= n .AND. SUBSTR(s, i, 1) == " "
         i = i + 1
      ENDDO
      value = .F.
      IF SUBSTR(s, i, 1) == "("
         i = i + 1
         out = out + _ScFunc(LEFT(t, 10))
         DO WHILE i <= n .AND. SUBSTR(s, i, 1) == " "
            i = i + 1
         ENDDO
         value = .NOT. SUBSTR(s, i, 1) == ")"
         IF .NOT. value
            i = i + 1
            out = out + "e"
         ENDIF
      ELSEIF SUBSTR(s, i, 2) == "->"
         k = i + 2
         i = _ScWord(up, k)
         c = SUBSTR(up, k, i - k)
         IF t == "M" .OR. t == "MEMVAR"
            FOR j = 1 TO FCOUNT()               && (it can't tell the variable from a field with that name)
               _wrong = _wrong .OR. FIELD(j) == c
            NEXT
            out = out + "n" + CHR(LEN(c)) + c
         ELSE
            out = out + "a" + CHR(LEN(t + c) + 2) + t + "->" + c
         ENDIF
      ELSE
         IF check
            _gone = _gone .OR. TYPE(t) = "U"
         ENDIF
         out = out + "n" + CHR(LEN(t)) + t
         IF SUBSTR(s, i, 1) == "["
            i = i + 1
            out = out + "["
            value = .T.
         ENDIF
      ENDIF
   CASE value .AND. SUBSTR(up, k, 3) $ ".T. .Y. .F. .N."
      out = out + IIF(two $ ".T .Y", "y", "f")
      i = k + 3
      value = .F.
   CASE value .AND. (c == "!" .OR. SUBSTR(up, k, 5) == ".NOT.")
      out = out + "!"
      i = IIF(c == "!", i, k + 5)
   CASE value .AND. c $ "+-("
      out = out + IIF(c == "+", "", c)
   CASE value
      _wrong = .T.
      EXIT
   CASE c $ "),]"
      out = out + c
      value = c == ","
   CASE SUBSTR(up, k, 5) == ".AND."
      out = out + "o" + CHR(2) + _OP("AND")
      i = k + 5
      value = .T.
   CASE SUBSTR(up, k, 4) == ".OR."
      out = out + "o" + CHR(1) + _OP("OR")
      i = k + 4
      value = .T.
   OTHERWISE
      * two signs, or one: where they stand in the list tells the instruction
      p = AT(two, "==<=>=<>!=")
      IF p % 2 = 1
         i = k + 2
         t = CHR(4) + SUBSTR(_OP("SAME") + _OP("LE") + _OP("GE") + _OP("NE") + _OP("NE"), (p + 1) / 2, 1)
      ELSE
         p = AT(c, "=<>#$+-*/%")
         t = CHR(IIF(p < 6, 4, IIF(p < 8, 5, 6))) + SUBSTR(_OP("EQ") + _OP("LT") + _OP("GT") + _OP("NE") + _OP("IN") + _OP("ADD") + _OP("SUB") + _OP("MUL") + _OP("DIV") + _OP("MOD"), p, 1)
      ENDIF
      IF p = 0
         _wrong = .T.
         EXIT
      ENDIF
      out = out + "o" + t
      value = .T.
   ENDCASE
ENDDO
_wrong = _wrong .OR. value
RETURN out

* The place behind a word
FUNCTION _ScWord(s, i)
LOCAL c := SUBSTR(s, i, 1)
DO WHILE c == "_" .OR. (c >= "A" .AND. c <= "Z") .OR. (c >= "0" .AND. c <= "9")
   i = i + 1
   c = SUBSTR(s, i, 1)
ENDDO
RETURN i

* A function: what stands for it
FUNCTION _ScFunc(name)
LOCAL k := 1, t, p
DO WHILE .T.
   t = _TABLE(k)
   IF LEN(t) = 0
      EXIT
   ENDIF
   p = AT(" " + name + "(", t)
   IF p > 0
      t = SUBSTR(t, p + LEN(name) + 2, 2)
      IF ASC(SUBSTR(t, 2)) = 255
         _user = .T.
         RETURN "U" + t
      ENDIF
      RETURN "F" + t
   ENDIF
   k = k + 1
ENDDO
p = AT(" " + name + "(", " IIF( IF( LEFT( RIGHT( MOD( ALLTRIM(")
_wrong = _wrong .OR. p = 0
RETURN LEFT(name, 1)

* The second half of the translation of an expression in a text (see _eval.prg): what _scan.prg made of it becomes p-code (docs/PCODE.md)
* This is a part of C64 Ketch: the compiler adds it to a program that uses it
* _Transl(words, 0): the p-code.  _Transl(code, at): write that in the reserve
* _fix: the places in the code where a jump is: they are counted from the begin of the code, and get their real number when it is written
*
* HOW IT WORKS. Values are written at once, in their order. An operator waits on a stack until one comes that binds less: so a + b * c gives a b c * +
* Six characters for each on the stack: how strong it binds (0: a bracket), what it is, and for brackets: the number of the function, how many
* values it wants, how many there were, and where the code of the last one begins
FUNCTION _Transl(s, at)
LOCAL i, k
PRIVATE _code, _stack, _top
IF at > 0
   k = _POOL() - 41680 + at
   FOR i = 1 TO LEN(_fix)
      at = ASC(SUBSTR(_fix, i, 1))
      s = _TrPut(s, at, k + ASC(SUBSTR(s, at + 1, 1)))
   NEXT
   k = k + 41679
   FOR i = 1 TO LEN(s)
      POKE(k + i, ASC(SUBSTR(s, i, 1)))
   NEXT
   RETURN 0
ENDIF
_TrAll(s, .F.)
* A text in the p-code can be written over later. So a text that can come out of the expression must be a copy
IF .NOT. _wrong .AND. (_user .OR. _top < 1 .OR. _top > 4)
   _TrAll(s, .T.)
ENDIF
RETURN _code + _OP("RET")

* Two bytes in the code, behind place p
FUNCTION _TrPut(s, p, n)
RETURN LEFT(s, p) + CHR(n % 256) + CHR(INT(n / 256)) + SUBSTR(s, p + 3)

* A jump: its place is filled in when the code is at the end of it
FUNCTION _TrJump(op)
LOCAL p := CHR(LEN(_code) + 1)
_code = _code + op + CHR(0) + CHR(0)
_fix = _fix + p
RETURN p

PROCEDURE _TrPush(p, kind, no, from)
_stack = _stack + CHR(p) + kind + no + CHR(0) + from
RETURN

* What binds as strong as p or stronger comes from the stack into the code
PROCEDURE _TrTake(p)
LOCAL e := SUBSTR(_stack, -6)
DO WHILE LEN(e) > 0 .AND. ASC(e) >= p
   _top = ASC(e)
   IF _top < 3                                  && .OR., .AND.: the jump over the right side
      _code = _TrPut(_code, ASC(SUBSTR(e, 6)), LEN(_code))
   ELSE
      _code = _code + SUBSTR(e, 2, 1)
   ENDIF
   _stack = LEFT(_stack, LEN(_stack) - 6)
   e = SUBSTR(_stack, -6)
ENDDO
RETURN

* The end of a function or a bracket, whose entry on the stack this was
PROCEDURE _TrClose(e)
LOCAL kind := SUBSTR(e, 2, 1), no := SUBSTR(e, 3, 1), n := ASC(SUBSTR(e, 5, 1)), from := ASC(SUBSTR(e, 6, 1)), part
part = SUBSTR(_code, from + 1)
_top = 8
DO CASE
CASE kind == "("
CASE kind == "["
   _code = _code + _OP("ELEM")
CASE kind == "U"
   _code = _code + _OP("CALL") + no + CHR(n)
CASE kind == "F"
   e = ASC(SUBSTR(e, 4, 1))
   _wrong = _wrong .OR. n < INT(e / 16) .OR. n > e % 16
   _code = _code + _OP("FUNC") + no + CHR(n)
CASE kind == "A"
   _wrong = _wrong .OR. n <> 1
   _code = _code + _OP("FUNC") + _FN("TRIM") + CHR(1) + _OP("FUNC") + _FN("LTRIM") + CHR(1)
CASE kind == "I"
   _wrong = _wrong .OR. n <> 3
   IF n > 0
      _code = _TrPut(_code, from, LEN(_code))
   ENDIF
OTHERWISE                                       && LEFT, RIGHT and MOD: see call() in ketch.py
   IF n <> 2 .OR. (LEN(_fix) > 0 .AND. ASC(SUBSTR(_fix, -1)) >= from .AND. .NOT. kind == "L")
      _wrong = .T.                              && (the code of the last value is needed twice: no jumps in it)
   ENDIF
   IF kind == "M"
      _code = _code + _OP("MOD") + part + _OP("ADD") + part + _OP("MOD")
   ELSE
      IF kind == "R"
         _code = _code + _OP("NEG") + part
      ENDIF
      _code = _code + _OP("FUNC") + _FN("SUBSTR") + CHR(3)
   ENDIF
ENDCASE
RETURN

* All of it. copy: texts are copied
FUNCTION _TrAll(s, copy)
LOCAL i := 1, c, t, e, kind, n
_code = ""
_stack = ""
_fix = ""
_top = 8
DO WHILE i <= LEN(s) .AND. .NOT. _wrong
   c = SUBSTR(s, i, 1)
   i = i + 1
   DO CASE
   CASE c $ "ntda"
      t = _OP("TEXT") + SUBSTR(s, i, ASC(SUBSTR(s, i)) + 1)
      i = i + LEN(t) - 1
      DO CASE
      CASE c == "n"
         t = t + _OP("MACRO") + _OP("VAR") + CHR(255)
      CASE c == "a"
         t = t + _OP("INT") + CHR(3) + _OP("CALL") + _PROC("_EVAL") + CHR(2)
      CASE c == "d"
         t = IIF(LEN(t) < 5, _OP("INT") + CHR(VAL(SUBSTR(t, 3))), t + _OP("FUNC") + _FN("VAL") + CHR(1))
      CASE copy
         t = _OP("TEXT") + CHR(0) + t + _OP("ADD")
      ENDCASE
      _code = _code + t
   CASE c $ "yf"
      _code = _code + IIF(c == "y", _OP("TRUE"), _OP("FALSE"))
   CASE c == "!"
      _TrPush(3, _OP("NOT"), "  ", " ")
   CASE c == "-"
      _TrPush(7, _OP("NEG"), "  ", " ")
   CASE c == "o"
      n = ASC(SUBSTR(s, i, 1))
      t = SUBSTR(s, i + 1, 1)
      i = i + 2
      _TrTake(n)
      _TrPush(n, t, "  ", IIF(n < 3, _TrJump(t), " "))
   CASE c $ "FU"
      _TrPush(0, c, SUBSTR(s, i, 2), CHR(LEN(_code)))
      i = i + 2
   CASE c $ "([LRMAI"
      _TrPush(0, c, "  ", CHR(LEN(_code)))
   OTHERWISE                                    && ) ] , e
      _TrTake(1)
      e = SUBSTR(_stack, -6)
      _stack = LEFT(_stack, MAX(LEN(_stack) - 6, 0))
      kind = SUBSTR(e, 2, 1)
      IF LEN(e) = 0 .OR. (kind == "[") <> (c == "]") .OR. (c == "," .AND. kind $ "([")
         _wrong = .T.
         EXIT
      ENDIF
      IF .NOT. c == "e"                         && one more value
         n = ASC(SUBSTR(e, 5, 1)) + 1
         t = SUBSTR(e, 6, 1)
         IF kind == "I"
            IF n = 1
               t = _TrJump(_OP("JF"))
            ELSEIF n = 2
               t = _TrJump(_OP("JMP"))
               _code = _TrPut(_code, ASC(SUBSTR(e, 6)), LEN(_code))
            ENDIF
         ELSEIF c == ","
            t = CHR(LEN(_code))
            IF kind == "L"
               _code = _code + _OP("INT") + CHR(1)
            ENDIF
         ENDIF
         e = LEFT(e, 4) + CHR(n) + t
      ENDIF
      IF c == ","
         _stack = _stack + e
      ELSE
         _TrClose(e)
      ENDIF
   ENDCASE
ENDDO
_TrTake(1)
_wrong = _wrong .OR. LEN(_stack) > 0
RETURN 0

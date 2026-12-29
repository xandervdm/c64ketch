* &name with more than a name in it, &(value), and SET FILTER TO &name. Such a text is translated into p-code by _SCAN() and _TRANSL(). This remembers
* where that is, so that it is done only once for a text, and lets the procedure (MACRO) jump there. The caller calls (MACRO) next.
* This is a part of C64 Ketch: the compiler adds it to a program that uses it
* _Eval(text): get ready for it.  _Eval(text, 1): and it is the filter of this table.  _Eval(): get ready for that filter
* _Eval(text, 2): its kind, for TYPE().  _Eval("alias->field", 3): that value
FUNCTION _Eval(s, what)
STATIC text[6], place[6], own[6], filter[6], last := 0, next := 1, free := 3
LOCAL i, at, code
IF PCOUNT() < 2
   IF PCOUNT() = 0
      s = filter[SELECT()]
   ENDIF
   IF last > 0
      IF text[last] == s                        && the same as last time: nothing to do
         RETURN 0
      ENDIF
   ENDIF
   what = 0
ENDIF
PRIVATE _fix, _wrong := .F., _user := .F., _gone := .F.
i = 0
IF what = 3
   code = SELECT()
   i = AT("->", s)
   at = LEFT(s, i - 1)
   SELECT &at
   s = SUBSTR(s, i + 2)
   s = &s
   SELECT (code)
   RETURN s
ENDIF
IF last > 0
   FOR i = 6 TO 1 STEP -1
      IF VALTYPE(text[i]) = "C"
         IF text[i] == s
            EXIT
         ENDIF
      ENDIF
   NEXT
ENDIF
IF i < 1
   code = _SCAN(s, what = 2)
   IF .NOT. _wrong
      code = _TRANSL(code, 0)
   ENDIF
   i = LEN(code) + 3 > _POOLSIZE()              && it doesn't fit
   _wrong = _wrong .OR. (i .AND. what = 2)
   IF what = 2 .AND. (_wrong .OR. _user .OR. _gone)
      RETURN IIF(_wrong, "UE", IIF(_user, "UI", "U"))
   ENDIF
   IF _wrong
      RETURN _not_a_good_expression             && stops the program: "no such variable", in ...-EV
   ENDIF
   IF i
      s = SPACE(255) + s                        && stops the program too: "text too long"
   ENDIF
   IF free + LEN(code) > _POOLSIZE()            && full: from the beginning. What was there must be translated again
      free = 3
   ENDIF
   at = free
   free = free + LEN(code)
   FOR i = 1 TO 6
      IF VALTYPE(text[i]) = "C" .AND. place[i] >= at .AND. place[i] < free
         text[i] = .F.
      ENDIF
   NEXT
   _TRANSL(code, at)                       && write it there
   i = next
   text[i] = s
   place[i] = at
   own[i] = _user                               && a function of the program is in it: TYPE() doesn't calculate that
   next = next % 6 + 1
ENDIF
IF what = 1
   filter[SELECT()] = s
ENDIF
last = i
at = _POOL() + place[i] - 41680                 && as a place in the p-code
POKE(_POOL() + 1, at % 256)
POKE(_POOL() + 2, INT(at / 256))
IF what = 2
   IF own[i]
      RETURN "UI"
   ENDIF
   BEGIN SEQUENCE
      s = VALTYPE(_RUN())
   RECOVER
      s = "UE"
   END
   RETURN s
ENDIF
RETURN 0

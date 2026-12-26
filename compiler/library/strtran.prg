* STRTRAN(text, old [, new]): puts new in the place of every old
* This is a part of C64 Ketch: the compiler adds it to a program that uses it.
FUNCTION StrTran(s, old, new)
LOCAL p, done := ""
IF VALTYPE(new) <> "C"
   new = ""
ENDIF
IF LEN(old) > 0
   p = AT(old, s)
   DO WHILE p > 0
      done = done + LEFT(s, p - 1) + new
      s = SUBSTR(s, p + LEN(old))
      p = AT(old, s)
   ENDDO
ENDIF
RETURN done + s

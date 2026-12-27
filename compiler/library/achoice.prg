* ACHOICE(top, left, bottom, right, items [, can [, "function" [, first [, line]]]])
* A list to choose from: the number of the item, or 0. The items end at the first empty one.
* A letter goes to the next item that begins with it, or with it in brackets: (C)opy.
* This is a part of C64 Ketch: the compiler adds it to a program that uses it. func is the number of the function, or no number.
FUNCTION AChoice(t, l, b, r, a, can, func, i, y)
LOCAL h := b - t + 1, n := 0, top, new, key, mode := 0, x := 2
IF VALTYPE(func) <> "N"
   func = 0
ENDIF
IF VALTYPE(can) = "U"
   can = .T.
ENDIF
DO WHILE n < LEN(a) .AND. .NOT. EMPTY(a[n + 1])
   n = n + 1
ENDDO
i = IIF(VALTYPE(i) = "N", MAX(1, MIN(i, n)), 1)
new = _AcNext(can, i, n, 1)
i = IIF(new = 0, _AcNext(can, i, 1, -1), new)
top = MAX(1, MIN(i - IIF(VALTYPE(y) = "N", MIN(y, h - 1), 0), n - h + 1))
DO _AcDraw WITH (t), l, b, r - l + 1, a, n, (top)
IF i = 0
   IF func > 0
      _CALL(4, 0, 0, func)
   ENDIF
   RETURN 0
ENDIF
DO WHILE .T.
   @ t + i - top, l TO t + i - top, r INVERT
   key = INKEY()
   IF key = 0
      IF func > 0
         x = _CALL(mode, i, i - top, func)
         mode = 0
      ENDIF
      IF x > 1
         key = INKEY(0)
      ENDIF
   ENDIF
   @ t + i - top, l TO t + i - top, r INVERT
   new = i
   IF x > 1
      mode = 0
      DO CASE
      CASE key = 24                             && down
         new = _AcNext(can, i + 1, n, 1)
         mode = IIF(new = 0, 2, 0)              && (there is none)
      CASE key = 5                              && up
         new = _AcNext(can, i - 1, 1, -1)
         mode = IIF(new = 0, 1, 0)
      CASE key = 43 .OR. key = 3                && +: a page further
         new = _AcNext(can, MIN(n, i + h), 1, -1)
      CASE key = 45 .OR. key = 18               && -: a page back
         new = _AcNext(can, MAX(1, i - h), n, 1)
      CASE func > 0
         x = _CALL(3, i, i - top, func)
      CASE key = 13
         x = 1
      CASE key = 27 .OR. key = 19 .OR. key = 4
         x = 0
      CASE key = 1                              && HOME
         new = _AcNext(can, 1, n, 1)
      CASE key = 6                              && CLR
         new = _AcNext(can, n, 1, -1)
      OTHERWISE
         x = 3
      ENDCASE
   ENDIF
   IF x < 2
      RETURN IIF(x = 1, i, 0)
   ENDIF
   IF x = 3                                     && the next one that begins with this letter
      x = 0
      DO WHILE x < n
         x = x + 1
         new = (i + x - 1) % n + 1
         IF UPPER(SUBSTR(a[new], IIF(LEFT(a[new], 1) = "(", 2, 1), 1)) = UPPER(CHR(key)) .AND. _AcNext(can, new, new, 1) > 0
            EXIT
         ENDIF
         new = i
      ENDDO
      x = 2
   ENDIF
   IF new > 0 .AND. new <> i
      IF new < top .OR. new >= top + h          && another page
         top = MAX(1, MIN(IIF(new < i, new - h + 1, new), n - h + 1))
         DO _AcDraw WITH (t), l, b, r - l + 1, a, n, (top)
      ENDIF
      i = new
   ENDIF
ENDDO
RETURN 0

* The first item from i to last that can be chosen, or 0
FUNCTION _AcNext(can, i, last, by)
DO WHILE (last - i) * by >= 0
   IF IIF(VALTYPE(can) = "A", can[i], can)
      RETURN i
   ENDIF
   i = i + by
ENDDO
RETURN 0

PROCEDURE _AcDraw(t, l, b, w, a, n, i)
DO WHILE t <= b
   @ t, l SAY LEFT(IIF(i <= n, a[i], "") + SPACE(w), w)
   t = t + 1
   i = i + 1
ENDDO
RETURN

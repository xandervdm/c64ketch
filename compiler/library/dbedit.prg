* DBEDIT(top, left, bottom, right [, columns [, "function" [, pictures [, headings]]]])
* Shows the records of the selected table as a list.
* This is a part of C64 Ketch: the compiler adds it to a program that uses it. func is the number of the function, or no number.
FUNCTION DBEdit(t, l, b, r, cols, func, pics, heads)
LOCAL h, c := 1, key, mode := 0, x, rec, draw := .T., i, k, w
PRIVATE _n, _y, _from, _to
IF VALTYPE(r) <> "N"
   t = 0
   l = 0
   b = 24
   r = 79
ENDIF
h = b - t - 1
IF VALTYPE(func) <> "N"
   func = 0
ENDIF
_n = FCOUNT()
IF VALTYPE(cols) = "A"
   _n = 0
   DO WHILE _n < LEN(cols) .AND. .NOT. EMPTY(cols[_n + 1])
      _n = _n + 1
   ENDDO
ENDIF
IF _n = 0
   RETURN .F.
ENDIF
IF EOF()
   GO BOTTOM
ENDIF
* The columns: name, picture, heading, how wide, and where on the screen
DECLARE _name[_n], _pic[_n], _head[_n], _w[_n], _x[_n]
FOR i = 1 TO _n
   _name[i] = IIF(VALTYPE(cols) = "A", TRIM(cols[i]), FIELD(i))
   _head[i] = IIF(VALTYPE(heads) = "A", heads[i], SUBSTR(_name[i], RAT(">", _name[i]) + 1))
   _pic[i] = IIF(VALTYPE(pics) = "A", pics[i], IIF(VALTYPE(pics) = "C", pics, ""))
   DO _DbColumn WITH (i), r - l + 1
NEXT
_y = 0
_from = 1
DO WHILE .T.
   IF draw
      * Which columns fit?
      _from = MIN(_from, c) - 1
      DO WHILE .T.
         _from = _from + 1
         x = l
         FOR i = _from TO _n
            IF i > _from .AND. x + _w[i] > r + 1
               EXIT
            ENDIF
            _x[i] = x
            _to = i
            x = x + _w[i] + 3
         NEXT
         IF c <= _to
            EXIT
         ENDIF
      ENDDO
      @ t, l CLEAR TO b, r
      @ t + 1, l TO t + 1, r
      FOR i = _from TO _to
         @ t, _x[i] SAY _head[i]
         IF i > _from
            @ t, _x[i] - 2 TO b, _x[i] - 2
         ENDIF
      NEXT
      * The current record stays on its line, if there are enough before it
      rec = RECNO()
      i = 0
      DO WHILE i < _y
         SKIP -1
         IF BOF()
            EXIT
         ENDIF
         i = i + 1
      ENDDO
      _y = i
      i = t + 2
      DO WHILE i <= b .AND. .NOT. EOF()
         DO _DbRow WITH i
         SKIP
         i = i + 1
      ENDDO
      IF rec <= LASTREC()
         GO rec
      ENDIF
      draw = .F.
   ENDIF
   IF EOF()
      mode = 3                                  && no records
   ENDIF
   x = _x[c]
   @ t + 2 + _y, x TO t + 2 + _y, x + _w[c] - 1 INVERT
   rec = RECNO()
   w = 1
   key = INKEY()
   IF key = 0
      IF func > 0
         @ t + 2 + _y, x SAY ""
         w = _CALL(mode, c, func)
         mode = 0
      ENDIF
      IF w = 1 .AND. rec = RECNO()
         key = INKEY(0)
      ENDIF
   ENDIF
   @ t + 2 + _y, x TO t + 2 + _y, x + _w[c] - 1 INVERT
   IF key > 0
      mode = 0
   ENDIF
   DO CASE
   CASE key = 0
   CASE key = 24                                && down
      SKIP
      _y = _y + 1
      IF EOF()
         GO BOTTOM
         _y = _y - 1
         mode = 2
      ELSE
         IF _y = h                              && the next page
            _y = 0
            draw = .T.
         ENDIF
      ENDIF
   CASE key = 5                                 && up
      SKIP -1
      IF BOF()
         mode = 1
      ELSE
         IF _y = 0                              && the page before
            _y = h
            draw = .T.
         ENDIF
         _y = _y - 1
      ENDIF
   CASE key = 4                                 && right
      c = MIN(c + 1, _n)
      draw = c > _to
   CASE key = 19                                && left
      c = MAX(c - 1, 1)
      draw = c < _from
   CASE key = 43 .OR. key = 3                   && +: a page further
      SKIP h
      IF EOF()
         GO BOTTOM
         _y = h - 1
         mode = IIF(rec = RECNO(), 2, 0)
      ENDIF
      draw = rec <> RECNO()
   CASE key = 45 .OR. key = 18                  && -: a page back
      SKIP -h
      IF BOF()
         _y = 0
         mode = IIF(rec = RECNO(), 1, 0)
      ENDIF
      draw = rec <> RECNO()
   CASE key = 1                                 && HOME: the first record
      GO TOP
      _y = 0
      draw = .T.
   CASE key = 6                                 && CLR: the last one
      GO BOTTOM
      _y = h - 1
      draw = .T.
   CASE func > 0
      @ t + 2 + _y, x SAY ""
      w = _CALL(4, c, func)
      IF w = 1 .AND. rec = RECNO() .AND. .NOT. EOF()
         i = t + 2 + _y                         && (it can have changed, and a GET can be wider)
         @ i, l CLEAR TO i, r
         FOR k = _from + 1 TO _to
            @ i, _x[k] - 2 SAY CHR(179)
         NEXT
         DO _DbRow WITH i
      ENDIF
   CASE key = 13 .OR. key = 27
      w = 0
   ENDCASE
   IF w = 0
      EXIT
   ENDIF
   IF w = 2 .OR. (key = 0 .AND. rec <> RECNO())
      draw = .T.
   ENDIF
ENDDO
RETURN .T.

* The current record on line y
PROCEDURE _DbRow(y)
LOCAL i, n
FOR i = _from TO _to
   n = _name[i]
   IF EMPTY(_pic[i])
      @ y, _x[i] SAY &n
   ELSE
      @ y, _x[i] SAY IIF(">" $ n, _DbValue(n), &n) PICTURE _pic[i]
   ENDIF
NEXT
RETURN

* The value of "alias->name"
FUNCTION _DbValue(n)
LOCAL area := SELECT(), v := LEFT(n, AT("->", n) - 1)
SELECT &v
n = SUBSTR(n, AT("->", n) + 2)
v = &n
SELECT (area)
RETURN v

* Column i: how wide it is. Its picture stays empty if a SAY without one shows the same: that is faster
PROCEDURE _DbColumn(i, max)
LOCAL area := SELECT(), n := UPPER(_name[i]), k := AT("->", n), j, v, own := EMPTY(_pic[i])
IF k > 0
   v = LEFT(n, k - 1)
   SELECT &v
   n = SUBSTR(n, k + 2)
ENDIF
v = &n
IF own
   _pic[i] = ""
   IF VALTYPE(v) = "N"
      _pic[i] = "9999999999"
      FOR j = 1 TO FCOUNT()
         IF FIELD(j) == n
            _pic[i] = REPLICATE("9", FIELDSIZE(j))
            IF FIELDDECI(j) > 0
               _pic[i] = SUBSTR(_pic[i], FIELDDECI(j) + 2) + "." + LEFT(_pic[i], FIELDDECI(j))
            ENDIF
         ENDIF
      NEXT
      _pic[i] = REPLICATE("9", LEN(_head[i]) - LEN(_pic[i])) + _pic[i]
   ENDIF
ENDIF
j = LEN(TRANSFORM(v, _pic[i]))
_w[i] = MIN(MAX(j, LEN(_head[i])), max)
_head[i] = LEFT(_head[i], max)
DO CASE
CASE VALTYPE(v) = "N"
   _head[i] = SPACE(_w[i] - LEN(_head[i])) + _head[i]
CASE own .AND. VALTYPE(v) = "L"
   _pic[i] = "L"
CASE own .AND. (k > 0 .OR. j > max)
   _pic[i] = REPLICATE("X", _w[i])
ENDCASE
SELECT (area)
RETURN

* SAVE SCREEN, RESTORE SCREEN, SAVESCREEN(), RESTSCREEN() and SCROLL(). what: 1 save, 2 put back, 3 scroll
* This is a part of C64 Ketch: the compiler adds it to a program that uses it. _GETLINE() makes a text of a piece of a line: its characters and
* colours. _PUTLINE() is the other way round. They are in KETCH.EXTRA (runtime/extra.h)
* x: an array with a text for each line behind the first one; or how many lines to scroll, down if it is below 0
FUNCTION _Screen(what, t, l, b, r, x)
LOCAL i, w := r - l + 1, line
DO CASE
CASE what = 1
   x[1] = "a screen"
   FOR i = t TO b
      x[i - t + 2] = _GETLINE(_ROOM(), i, l, w)
   NEXT
CASE what = 2
   IF .NOT. x[1] == "a screen"                  && (an error if it is no array at all)
      RETURN x[0]
   ENDIF
   FOR i = t TO b
      _PUTLINE(x[i - t + 2], i, l, w)
   NEXT
CASE ABS(x) > b - t
   @ t, l CLEAR TO b, r
CASE x > 0
   FOR i = t TO b - x
      line = _GETLINE(_ROOM(), i + x, l, w)
      _PUTLINE(line, i, l, w)
   NEXT
   @ b - x + 1, l CLEAR TO b, r
CASE x < 0
   FOR i = b TO t - x STEP -1
      line = _GETLINE(_ROOM(), i + x, l, w)
      _PUTLINE(line, i, l, w)
   NEXT
   @ t, l CLEAR TO t - x - 1, r
ENDCASE
RETURN 0

* Add lines, or change line i. i = 0: articles, until the code is empty; i = -1: one line of text without an article
* A line lives in four arrays: _t[i] the text, _q[i] how many, _p[i] the price, _r[i] the record of the article. Nothing goes to the disk here
PROCEDURE DocAdd(i)
LOCAL new := i < 1, art := i = 0, y, c, d, q, p, t
DO WHILE .T.
   * Begin with an empty line, or with what is in the line now
   IF new
      IF _n = 15
         DO Warn WITH "One quote or invoice has at most 15 lines. Make a second one."
         RETURN
      ENDIF
      i = _n + 1
      _r[i] = 0
      c = SPACE(10)
      d = SPACE(30)
      t = "      F"
      q = 1.00
      p = 0.00
   ELSE
      c = LEFT(_t[i], 10)
      d = SUBSTR(_t[i], 11, 30)
      t = SUBSTR(_t[i], 41, 7)
      q = _q[i]
      p = _p[i]
   ENDIF
   y = 5 + i                                    && the place of line i on the screen
   IF art
      DO Keys WITH "RETURN with an empty code: ready    ? as the code: the list of articles", ""
      @ y, 0 GET c PICTURE "@!"
      READ
      IF EMPTY(c) .OR. LASTKEY() = 27
         EXIT
      ENDIF
      SEEK TRIM(c)
      * Not a complete code: choose from the list, that begins there
      IF .NOT. FOUND() .OR. .NOT. UPPER(code) == c
         DO PickArt WITH c
         DO DocScreen WITH .T.
         IF LASTKEY() = 27
            LOOP
         ENDIF
      ENDIF
      * What the article is now. It is copied: if its price changes later, this invoice stays as it was
      c = code
      d = descr
      t = unit + IIF(taxed, "T", "F")
      p = price
      _r[i] = RECNO()
      @ y, 0 SAY c + " " + d
      IF minimum > 0 .AND. _kind = "I" .AND. stock <= 0
         DO Warn WITH "According to the computer there are none in stock."
      ENDIF
   ELSEIF new
      t = "      " + IIF(Ask("With " + _taxname + " (Y/N)?", "YN") = "N", "F", "T")
   ENDIF
   DO Tell WITH "RETURN: next field.  RUN/STOP: leave"
   IF .NOT. art
      @ y, 11 GET d
   ENDIF
   @ y, 41 GET q PICTURE "99999.99"
   @ y, 58 GET p PICTURE "999999.99"
   READ
   IF LASTKEY() = 27
      EXIT
   ENDIF
   * Only now the line counts: RUN/STOP before this changes nothing
   _t[i] = c + d + t
   _q[i] = q
   _p[i] = p
   IF new
      _n = i
   ENDIF
   IF .NOT. art
      EXIT
   ENDIF
   * The line and the new total on the screen, and on to the next article
   DO Totals
   DO DocRow WITH i
   DO DocSum
ENDDO
RETURN

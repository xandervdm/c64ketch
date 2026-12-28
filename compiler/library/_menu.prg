* A menu with messages: @ r, c PROMPT text MESSAGE message, SET MESSAGE TO and MENU TO, in a file that uses MESSAGE
* This is a part of C64 Ketch: the compiler adds it to a program that uses it. (Without MESSAGE a menu is in the runtime)
* _Menu(r, c, text, message): one more choice.  _Menu(line, center): SET MESSAGE.  _Menu(first): MENU TO, gives the number
FUNCTION _Menu(r, c, text, message)
STATIC choice[16], n := 0, line := 0, center := .F.
LOCAL i, j, k, y, x, w, done := -1
IF PCOUNT() = 4
   n = n + 1
   choice[n] = CHR(r) + CHR(c) + CHR(LEN(text)) + text + message
   @ r, c SAY text
   RETURN 0
ENDIF
IF PCOUNT() = 2
   line = r
   center = c
   RETURN 0
ENDIF
i = IIF(VALTYPE(r) = "N", r, 1)
IF i < 1 .OR. i > n
   i = 1
ENDIF
IF n = 0
   RETURN 0
ENDIF
DO WHILE done < 0
   y = ASC(choice[i])
   x = ASC(SUBSTR(choice[i], 2))
   w = ASC(SUBSTR(choice[i], 3))
   message = LEFT(SUBSTR(choice[i], w + 4), 79)
   IF line > 0
      @ line, 0 CLEAR TO line, 79
      IF LEN(message) > 0
         @ line, IIF(center, INT((80 - LEN(message)) / 2), 0) SAY message
      ENDIF
   ENDIF
   @ y, x TO y, x + w - 1 INVERT
   WAIT ""                                      && (and not INKEY(): this way SET KEY works)
   k = LASTKEY()
   @ y, x TO y, x + w - 1 INVERT
   DO CASE
   CASE k = 13
      done = i
   CASE k = 27
      done = 0
   CASE k = 24 .OR. k = 4                       && down, right
      i = IIF(i = n, 1, i + 1)
   CASE k = 5 .OR. k = 19                       && up, left
      i = IIF(i = 1, n, i - 1)
   OTHERWISE                                    && the first letter; in "(C)ustomers" the C
      FOR j = 1 TO n
         text = SUBSTR(choice[j], 4, 2)
         IF UPPER(CHR(k)) == UPPER(SUBSTR(text, IIF(LEFT(text, 1) == "(", 2, 1), 1))
            done = j
            EXIT
         ENDIF
      NEXT
   ENDCASE
ENDDO
IF line > 0
   @ line, 0 CLEAR TO line, 79
ENDIF
n = 0
RETURN done

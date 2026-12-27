* The code isn't complete: choose from the list, beginning there. RUN/STOP: LASTKEY() is 27
PROCEDURE PickArt(c)
* SOFTSEEK: if nothing begins with this code, the list begins at the next one
LOCAL a[4]
SET SOFTSEEK ON
SEEK IIF(c = "?", "", TRIM(c))
SET SOFTSEEK OFF
IF c = "?"
   GO TOP
ELSEIF EOF()
   GO BOTTOM
ENDIF
a[1] = "code"
a[2] = "descr"
a[3] = "price"
a[4] = "stock"
DO Title WITH "Which article?"
DO Keys WITH "RETURN: this one   + and - for a page   RUN/STOP: none", ""
DBEDIT(2, 0, 21, 79, a)
RETURN

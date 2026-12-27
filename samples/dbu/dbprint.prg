* The records that the list shows, on paper or in a file: as many fields as fit in 80 characters
PROCEDURE DbPrint
LOCAL k := Ask("To the (P)rinter, or to a (F)ile?", "PF"), n := 0, w := 0, i, l := 0, page := 0, f, name
IF k = " "
   RETURN
ENDIF
IF k = "F"
   name = NewName("Name of the file:", LEFT(_tab, 8), ".TXT")
   IF EMPTY(name)
      RETURN
   ENDIF
   SET PRINTER TO (name + ".TXT")
ELSEIF .NOT. ISPRINTER()
   Ask("There is no printer. Press RETURN.", CHR(13))
   RETURN
ENDIF
* How many fields fit beside each other?
DO WHILE n < FCOUNT() .AND. w + Wide(MIN(n + 1, FCOUNT())) <= 79
   n = n + 1
   w = w + Wide(n) + 1
ENDDO
n = MAX(n, 1)
DO Tell WITH "Printing ..."
GO TOP
SET DEVICE TO PRINT
DO WHILE .NOT. EOF()
   * The top of a page: the name of the table, and the names of the fields
   IF l = 0
      page = page + 1
      @ 1, 0 SAY _tab + "   page " + LTRIM(STR(page))
      l = 3
      w = 0
      FOR i = 1 TO n
         @ l, w SAY FIELD(i)
         w = w + Wide(i) + 1
      NEXT
      l = 5
   ENDIF
   w = 0
   FOR i = 1 TO n
      f = FIELD(i)
      IF TYPE(f) = "N"
         @ l, w SAY STR(&f, FIELDSIZE(i), FIELDDECI(i))
      ELSE
         @ l, w SAY &f
      ENDIF
      w = w + Wide(i) + 1
   NEXT
   l = l + 1
   IF l > 60                                    && the page is full
      EJECT
      l = 0
   ENDIF
   SKIP
ENDDO
IF l > 0
   EJECT
ENDIF
SET DEVICE TO SCREEN
SET PRINTER TO
GO TOP
RETURN

* How wide field i is on paper
FUNCTION Wide(i)
RETURN MAX(LEN(FIELD(i)), IIF(TYPE(FIELD(i)) = "D", 10, IIF(TYPE(FIELD(i)) = "L", 3, FIELDSIZE(i))))

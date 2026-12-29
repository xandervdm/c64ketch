* What is in INCOMING: which lines are good, how many are new, and the first ones on the screen. Then it asks if that is right
* It is a file of its own, and so are the other steps, because two tables are open now: together they don't fit in the memory
* It shows: SEEK in one table for every record of another
PROCEDURE CheckIn(goods)
LOCAL key, new := 0, old := 0, bad, y := 12, r, n
DO Tell WITH "Looking what is in it ..."
bad = LeaveOut(goods)
* What is there already? _at notes the number of that record for each line, or 0: two characters, and 25 of them in a text. In a
* field of INCOMING it would be saved every few lines, and that takes long on a 1541
AFILL(_at, "")
SELECT 2
IF goods
   USE article
   DO Order WITH "artcode", "code"
ELSE
   USE customer
   DO Order WITH "custname", "name"
ENDIF
SELECT incoming
GO TOP
@ 9, 0 CLEAR
DO WHILE .NOT. EOF()
   key = UPPER(IIF(goods, code, name))
   SELECT 2
   SEEK key
   r = IIF(FOUND(), RECNO(), 0)
   SELECT incoming
   n = INT((new + old) / 25) + 1
   _at[n] = _at[n] + CHR(INT(r / 250) + 1) + CHR(r % 250 + 1)
   IF r > 0
      old = old + 1
   ELSE
      new = new + 1
   ENDIF
   IF y < 20
      IF goods
         @ y, 6 SAY code + " " + descr + STR(Amount(price, 999999), 12, 2)
      ELSE
         @ y, 6 SAY name + " " + town
      ENDIF
      y = y + 1
   ENDIF
   SKIP
ENDDO
@ 10, 4 SAY IIF(new + old > 8, "The first ones in it:", "What is in it:")
@ 21, 4 SAY LTRIM(STR(new)) + " new, " + LTRIM(STR(old)) + " there already" + IIF(bad > 0, ", " + LTRIM(STR(bad)) + IIF(bad = 1, " line", " lines") + " left out", "")
IF new + old = 0
   DO Warn WITH "There is nothing in it that can be used."
ELSEIF Ask("Is this right? Y: into the shop, N: leave everything as it is", "YN") = "Y"
   DO TakeIn WITH goods, new + old
ENDIF
RETURN

* What is in INCOMING goes into the shop. _at has the number of the record in that table, or 0: a new one. See checkin.prg
* It shows: two tables at the same time: incoming->price is the field of the other one. And doing many changes without the index:
* that is much quicker on a 1541. Order makes a new index when the table is opened again
PROCEDURE TakeIn(goods, n)
LOCAL no := 0, i := 0, e, s, r
SELECT 2
SET INDEX TO
IF goods
   ERASE artcode.64x
ELSE
   ERASE custname.64x
   IF LASTREC() > 0                             && the last one in the file has the highest number
      GO LASTREC()
      no = number
   ENDIF
ENDIF
SELECT incoming
GO TOP
BEGIN SEQUENCE
   DO WHILE .NOT. EOF()
      s = SUBSTR(_at[INT(i / 25) + 1], i % 25 * 2 + 1, 2)
      r = (ASC(s) - 1) * 250 + ASC(SUBSTR(s, 2)) - 1
      i = i + 1
      DO Tell WITH LTRIM(STR(i)) + " of " + LTRIM(STR(n)) + " ..."
      SELECT 2
      IF r > 0
         GO r
      ELSE
         APPEND BLANK
      ENDIF
      IF goods
         DO OneArticle WITH r = 0
      ELSE
         IF r = 0
            no = no + 1
            REPLACE number WITH no, since WITH DATE(), name WITH incoming->name, days WITH 0, owes WITH 0
         ENDIF
         DO OneCust
      ENDIF
      SELECT incoming
      SKIP
   ENDDO
   CLOSE DATABASES                              && saves it; and without the tables there is room for the code that comes back
   DO Warn WITH "Ready: " + LTRIM(STR(n)) + IIF(goods, " articles.", " customers.")
RECOVER
   e = MESSAGE()
   DO TakeEnd WITH goods, no, e
END
RETURN

* The disk is full, probably. INCOMING goes first: that gives room to save the rest
PROCEDURE TakeEnd(goods, no, e)
BEGIN SEQUENCE
   SELECT incoming
   USE
   ERASE incoming.dbf
   SELECT 2
   GO MAX(LASTREC(), 1)                         && the last one can be a new record in which nothing was filled in yet
   IF goods .AND. EMPTY(code) .AND. .NOT. EOF()
      REPLACE code WITH "?"
   ENDIF
   IF .NOT. goods .AND. EMPTY(name) .AND. .NOT. EOF()
      REPLACE name WITH "?", number WITH no
   ENDIF
   CLOSE DATABASES
   DO Warn WITH "Not all is in the shop: " + e + ". Make room, read it again."
RECOVER
   DO Warn WITH "The last ones are not saved: " + e + ". Make room, and start again."
   QUIT
END
RETURN

* The current line into the current article. What is empty changes nothing
PROCEDURE OneArticle(new)
IF new
   REPLACE code WITH UPPER(incoming->code), unit WITH "each", taxed WITH .T., stock WITH Amount(incoming->stock, 99999), price WITH 0, cost WITH 0, minimum WITH 0
ENDIF
IF .NOT. EMPTY(incoming->descr)
   REPLACE descr WITH incoming->descr
ENDIF
IF .NOT. EMPTY(incoming->unit)
   REPLACE unit WITH incoming->unit
ENDIF
IF .NOT. EMPTY(incoming->price)
   REPLACE price WITH Amount(incoming->price, 999999)
ENDIF
IF .NOT. EMPTY(incoming->cost)
   REPLACE cost WITH Amount(incoming->cost, 999999)
ENDIF
IF .NOT. EMPTY(incoming->minimum)
   REPLACE minimum WITH Amount(incoming->minimum, 99999)
ENDIF
IF .NOT. EMPTY(incoming->supplier)
   REPLACE supplier WITH incoming->supplier
ENDIF
IF .NOT. EMPTY(incoming->taxed)
   REPLACE taxed WITH .NOT. UPPER(incoming->taxed) $ "FN0"
ENDIF
RETURN

* The current line into the current customer
PROCEDURE OneCust
IF .NOT. EMPTY(incoming->contact)
   REPLACE contact WITH incoming->contact
ENDIF
IF .NOT. EMPTY(incoming->street)
   REPLACE street WITH incoming->street
ENDIF
IF .NOT. EMPTY(incoming->town)
   REPLACE town WITH incoming->town
ENDIF
IF .NOT. EMPTY(incoming->phone)
   REPLACE phone WITH incoming->phone
ENDIF
IF .NOT. EMPTY(incoming->days)
   REPLACE days WITH Amount(incoming->days, 365)
ENDIF
IF .NOT. EMPTY(incoming->note)
   REPLACE note WITH incoming->note
ENDIF
RETURN

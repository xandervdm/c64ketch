* Write one of the files. what: 1 articles, 2 customers, 3 invoices, 4 payments
PROCEDURE WriteFile(what)
LOCAL table := "article", file := "articles.csv", n
DO CASE
CASE what = 2
   table = "customer"
   file = "customers.csv"
CASE what = 3
   table = "invoice"
   file = "invoices.csv"
CASE what = 4
   table = "payment"
   file = "payments.csv"
ENDCASE
IF what > 2 .AND. .NOT. FromTo(IIF(what = 3, "Invoices", "Payments"))
   RETURN
ENDIF
* A table can be missing, on a disk of an older version of the shop: shop.prg makes it then
BEGIN SEQUENCE
   USE (table)
RECOVER
   RUN shop WITH "M" + _shop
END
* COUNT first: a file without lines is of no use
DO CASE
CASE what = 3
   COUNT TO n FOR kind = "I" .AND. day >= _from .AND. day <= _to
CASE what = 4
   COUNT TO n FOR day >= _from .AND. day <= _to
OTHERWISE
   n = LASTREC()
ENDCASE
IF n = 0
   DO Warn WITH IIF(what > 2, "There is nothing between these dates.", "There is nothing to write yet.")
   USE
   RETURN
ENDIF
IF FILE(file)
   IF Ask(UPPER(file) + " is there already. Replace it (Y/N)?", "YN") <> "Y"
      USE
      RETURN
   ENDIF
   ERASE (file)
ENDIF
DO Tell WITH "Writing " + UPPER(file) + " ..."
* When the disk is full, Ketch takes away what was written, and RECOVER tells it
BEGIN SEQUENCE
   DO CASE
   CASE what = 3
      COPY TO (file) FIELDS number, day, custno, name, ref, net, tax, total, paid, due FOR kind = "I" .AND. day >= _from .AND. day <= _to DELIMITED
   CASE what = 4
      COPY TO (file) FIELDS invoice, day, custno, name, amount, how FOR day >= _from .AND. day <= _to DELIMITED
   OTHERWISE
      COPY TO (file) DELIMITED                  && all fields
   ENDCASE
   DO Warn WITH UPPER(file) + " is on the disk, with " + LTRIM(STR(n)) + IIF(n = 1, " line.", " lines.")
RECOVER
   DO Warn WITH "NOT WRITTEN: " + MESSAGE() + "."
END
USE
RETURN

* Ask for two dates. .F. after RUN/STOP
FUNCTION FromTo(s)
DO Title WITH s + " for the PC"
@ 6, 20 SAY "From this day        " GET _from VALID .NOT. EMPTY(_from)
@ 8, 20 SAY "To this day, included" GET _to VALID _to >= _from
DO Tell WITH "RETURN: next field.  RUN/STOP: leave"
READ
RETURN LASTKEY() <> 27

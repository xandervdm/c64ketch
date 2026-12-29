* Read articles (goods is .T.) or customers from a text file. The lines go into a table of their own first, INCOMING, so a wrong
* file does no harm: the user sees what is in it before anything in the shop changes: checkin.prg. Then takein.prg does the rest
* It shows: APPEND FROM ... DELIMITED, and checking what comes from outside
PROCEDURE ReadFile(goods)
LOCAL file
DO Title WITH IIF(goods, "New articles and prices", "More customers")
@ 2, 4 SAY "Each line of the file is " + IIF(goods, "an article", "a customer") + ", with commas between:"
IF goods
   @ 4, 6 SAY "code, description, unit, price, cost, stock, minimum, supplier, taxed"
   @ 6, 4 SAY "Is the code there already? Then the description, the price and so on change."
   @ 7, 4 SAY "Its stock stays as it is."
ELSE
   @ 4, 6 SAY "number, name, contact, street, town, phone, days to pay, note"
   @ 6, 4 SAY "Is the name there already? Then the address and so on change. A new customer"
   @ 7, 4 SAY "gets the next number, whatever number is in the file."
ENDIF
@ 8, 4 SAY "What is empty in the file, or missing at the end of a line, changes nothing."
file = UPPER(Line("The name of the file:", 16))
IF EMPTY(file)
   RETURN
ENDIF
IF .NOT. "." $ file
   file = file + ".CSV"
ENDIF
IF LEN(file) > 16 .OR. .NOT. FILE(file)
   DO Warn WITH file + " isn't on this disk."
   RETURN
ENDIF
DO Tell WITH "Reading " + file + " ..."
IF FILE("incoming.dbf")
   ERASE incoming.dbf
ENDIF
* Amounts are texts here: Amount() understands more ways to write them than APPEND FROM.
BEGIN SEQUENCE
   IF goods
      CREATE TABLE incoming (code C(10), descr C(30), unit C(6), price C(12), cost C(12), stock C(12), minimum C(12), supplier C(25), taxed C(1))
   ELSE
      CREATE TABLE incoming (code C(6), name C(30), contact C(25), street C(30), town C(30), phone C(18), days C(6), note C(40))
   ENDIF
   APPEND FROM (file) DELIMITED
RECOVER
   DO Warn WITH "That didn't work: " + MESSAGE() + "."
   DO Forget
   RETURN
END
IF LASTREC() > 500
   DO Warn WITH "That are more than 500 lines. Cut the file in pieces."
   DO Forget
   RETURN
ENDIF
IF ";" $ code
   DO Warn WITH "There must be commas between the fields, not semicolons."
   DO Forget
   RETURN
ENDIF
BEGIN SEQUENCE
   DO CheckIn WITH goods
RECOVER
   DO Warn WITH "That didn't work: " + MESSAGE() + "."
END
DO Forget
RETURN

* Close all, and take INCOMING away
PROCEDURE Forget
CLOSE DATABASES
IF FILE("incoming.dbf")
   ERASE incoming.dbf
ENDIF
RETURN

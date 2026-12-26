* Customers and their orders: a small but complete program.
* It needs customer.dbf and orders.dbf, and makes the index custname.64x.
* This part is always in memory. The rest is in files of their own (newone.prg, find.prg ...): the C64 loads them when
* they are called.
LOCAL choice := 1
PUBLIC today, terms
terms = 30                              && days a customer has to pay
today = DATE()                          && a C64 doesn't know the date, so we ask once
IF EMPTY(today)
   today = CTOD("25/12/2026")
ENDIF

DO Title WITH "CUSTOMERS AND ORDERS"
@ 10, 24 SAY "What is the date today?" GET today VALID .NOT. EMPTY(today)
READ
DATE(today)                             && the next program knows it too
@ 12, 24 SAY "Opening the tables ..."
SELECT 1
USE customer
SELECT 2
USE orders
SELECT customer
IF FILE("custname.64x")                 && opening the index is quicker than making it again
   SET INDEX TO custname
ELSE
   INDEX ON UPPER(lastname) TO custname
ENDIF

DO WHILE .T.
   DO Title WITH "CUSTOMERS AND ORDERS"
   @ 4, 24 TO 17, 55
   @ 5, 30 PROMPT "(N)ew customer      "
   @ 6, 30 PROMPT "(F)ind a customer   "
   @ 7, 30 PROMPT "(B)rowse            "
   @ 8, 30 PROMPT "(E)nter an order    "
   @ 9, 30 PROMPT "(I)nvoice           "
   @ 10, 30 PROMPT "(P)ayments          "
   @ 11, 30 PROMPT "(O)verdue orders    "
   @ 12, 30 PROMPT "(T)otals            "
   @ 13, 30 PROMPT "(M)onths            "
   @ 14, 30 PROMPT "(H)ousekeeping      "
   @ 16, 30 PROMPT "(L)eave             "
   SELECT orders
   @ 19, 24 SAY LTRIM(STR(LASTREC())) + " orders in the file"
   SELECT customer
   @ 18, 24 SAY LTRIM(STR(LASTREC())) + " customers in the file"
   @ 23, 2 SAY "Press the letter in brackets, or use the cursor keys and RETURN"
   MENU TO choice
   DO CASE
   CASE choice = 1
      DO NewOne
   CASE choice = 2
      DO Find
   CASE choice = 3
      DO Browse
   CASE choice = 4
      DO NewOrder
   CASE choice = 5
      DO Invoice WITH 0
   CASE choice = 6
      DO Payment
   CASE choice = 7
      DO Overdue
   CASE choice = 8
      DO Total
   CASE choice = 9
      DO Months
   CASE choice = 10
      DO House
   OTHERWISE
      EXIT
   ENDCASE
ENDDO
CLOSE DATABASES
CLEAR
? "Goodbye."
RETURN

* An empty screen with a heading
PROCEDURE Title(text)
   CLEAR
   @ 0, 0 TO 2, 79
   @ 1, 3 SAY text
   @ 1, 67 SAY today
   RETURN

* An amount as we always show it
FUNCTION Money(x)
RETURN TRANSFORM(x, "9,999,999.99")

* Show a question on line 23, and wait for one of these keys; RUN/STOP gives a blank
FUNCTION Ask(text, keys)
   LOCAL key := 0
   @ 23, 2 CLEAR TO 23, 77
   @ 23, 2 SAY text
   DO WHILE .NOT. UPPER(CHR(key)) $ keys
      key = INKEY(0)
      IF key = 27
         RETURN " "
      ENDIF
   ENDDO
   RETURN UPPER(CHR(key))

* Ask for a customer: the first letters are enough. .T. if there is one, and then customer is at its record
FUNCTION Pick()
   LOCAL name := SPACE(16)
   SELECT customer
   @ 4, 4 SAY "Name, or its first letters:" GET name
   READ
   IF EMPTY(name) .OR. LASTKEY() = 27
      RETURN .F.
   ENDIF
   SEEK UPPER(TRIM(name))
   IF .NOT. FOUND()
      Ask("Not found. Press RETURN.", CHR(13))
   ENDIF
   RETURN FOUND()

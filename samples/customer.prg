* A small customer file. It needs customer.dbf, and makes the index custname.64x.
* NewOne, Find, Browse and Total are files of their own (newone.prg ...): the C64 loads them when they are called.
PUBLIC count
choice = 1
USE customer
INDEX ON UPPER(lastname) TO custname
DO WHILE .T.
   CLEAR
   @ 1, 20 TO 12, 59 DOUBLE
   @ 2, 33 SAY "CUSTOMER FILE"
   @ 4, 30 PROMPT "New customer"
   @ 5, 30 PROMPT "Find a customer"
   @ 6, 30 PROMPT "Browse"
   @ 7, 30 PROMPT "Total balance"
   @ 8, 30 PROMPT "Leave"
   @ 10, 26 SAY LTRIM(STR(LASTREC())) + " customers in the file"
   MENU TO choice
   DO CASE
   CASE choice = 1
      DO NewOne
   CASE choice = 2
      DO Find
   CASE choice = 3
      DO Browse
   CASE choice = 4
      DO Total
   OTHERWISE
      EXIT
   ENDCASE
ENDDO
CLOSE DATABASES
CLEAR
? "Goodbye."
RETURN

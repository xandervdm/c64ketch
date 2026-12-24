* Two tables at the same time: the orders, with the name and the city of the customer from the other table.
* It needs orders.dbf and customer.dbf, and makes the index custname.64x.
LOCAL total := 0, open := 0, answer := "Y"
USE customer
INDEX ON UPPER(lastname) TO custname
SELECT 0
USE orders

CLEAR
? "Order  Day        Customer                         City              Amount"
? REPLICATE("-", 74)
DO WHILE .NOT. EOF()
   SELECT customer
   SEEK UPPER(TRIM(orders->name))
   ? STR(orders->number, 5), orders->day, SUBSTR(TRIM(firstname) + " " + TRIM(lastname) + SPACE(32), 1, 32), city, ;
      TRANSFORM(orders->amount, "9,999.99")
   SELECT orders
   total = total + amount
   IF .NOT. paid
      ?? " open"
      open = open + amount
   ENDIF
   IF ROW() > 20
      ?
      WAIT "A key for more ..."
      CLEAR
   ENDIF
   SKIP
ENDDO
?
? "Total " + TRANSFORM(total, "99,999.99") + ", still open " + TRANSFORM(open, "99,999.99")

* What does one customer still have to pay?
SELECT customer
GO TOP
DO WHILE .NOT. EOF()
   SELECT orders
   SUM amount TO open FOR name = customer->lastname .AND. .NOT. paid
   IF open > 0
      ? customer->lastname, TRANSFORM(open, "9,999.99")
   ENDIF
   SELECT customer
   SKIP
ENDDO
?
WAIT

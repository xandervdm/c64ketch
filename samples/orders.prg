* Two tables at the same time: the orders, with the name and the city of the customer from the other table.
* It needs orders.dbf and customer.dbf, and makes the index custname.64x.
* It shows: work areas (SELECT), SEEK in one table for each record of another, and SUM with a condition
LOCAL total := 0, open := 0, answer := "Y"
USE customer
INDEX ON UPPER(lastname) TO custname
SELECT 0                                        && a work area that is still free, for the second table
USE orders

CLEAR
? "Order  Day        Customer                         City              Amount"
? REPLICATE("-", 74)
* For each order: find the customer, and print fields of both tables. orders->name is a field of the table that is not selected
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
   IF ROW() > 20                                && the screen is full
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
   * For each customer all orders are read. That is fine for a small table; for a big one an index is better
   SUM amount TO open FOR name = customer->lastname .AND. .NOT. paid
   IF open > 0
      ? customer->lastname, TRANSFORM(open, "9,999.99")
   ENDIF
   SELECT customer
   SKIP
ENDDO
?
WAIT

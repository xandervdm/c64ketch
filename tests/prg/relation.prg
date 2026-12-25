* DISK: customer.dbf=samples/customer.dbf orders.dbf=samples/orders.dbf
* SET RELATION: one table follows another, over a key or a record number, also two steps
LOCAL i
USE customer
INDEX ON UPPER(lastname) TO name
SELECT 2
USE orders
SET RELATION TO UPPER(name) INTO customer
FOR i = 1 TO 5
   ? number, name, customer->lastname, customer->city, TRIM(name) == TRIM(customer->lastname)
   SKIP
NEXT
* In a condition, and in the other area
COUNT TO i FOR customer->country = "Ireland"
? "Ireland", i
GO 3
SELECT customer
? RECNO(), TRIM(lastname), TRIM(orders->name), EOF(), FOUND()
* What the program does there itself stays until the first table moves
SKIP
? TRIM(lastname)
SELECT orders
? TRIM(customer->lastname)
SKIP
? TRIM(name), TRIM(customer->lastname)
* Nothing found: the end of the table, empty fields
REPLACE name WITH "Nobody"
SKIP
SKIP -1
? "[" + customer->lastname + "]", customer->balance
SELECT customer
? EOF(), FOUND()
* Beyond the last record
SELECT orders
GO BOTTOM
SKIP
? EOF(), "[" + TRIM(customer->city) + "]"
* A record number, without an index; and a table that follows a table that follows
SELECT 3
CREATE TABLE step (rec N(3), what C(10))
APPEND BLANK
REPLACE rec WITH 5, what WITH "five"
APPEND BLANK
REPLACE rec WITH 2, what WITH "two"
SET RELATION TO rec INTO orders
GO TOP
? what, orders->number, orders->name, customer->city
SKIP
? what, orders->number, orders->name, customer->city
SKIP
? EOF(), orders->number, "[" + TRIM(customer->city) + "]"
* No longer
SET RELATION TO
GO TOP
? orders->number
SELECT orders
GO 1
? TRIM(customer->lastname)
* Closing the other table ends it too
SELECT customer
USE
SELECT orders
GO 2
? TRIM(name)
? customer->lastname

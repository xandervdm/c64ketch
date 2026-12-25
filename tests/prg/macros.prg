* DISK: customer.dbf=samples/customer.dbf:20 orders.dbf=samples/orders.dbf
* &name: the text in name is the name of a field or variable
total = 5
f = "total"
? &f, &f. + 1, TYPE(f), TYPE("nothing"), TYPE("f")
&f = 7
? total
STORE 8 TO &f, x
? total, x
file = "customer"
USE &file ALIAS cust
? FCOUNT(), FIELD(1), FIELDNAME(7), "[" + FIELD(0) + FIELD(99) + "]"
FOR i = 1 TO FCOUNT()
   f = FIELD(i)
   ? f, TYPE(f), &f
NEXT
* COMPANY and PHONE are names that this program doesn't have
f = "Phone "
REPLACE &f WITH "none"
? &f
REPLACE ALL &f WITH TRIM(&f) + "!" FOR RECNO() < 3
g = "Company"
GO 1
? &f, &g
f = "city"
INDEX ON UPPER(&f) TO bycity
? city
f = "balance"
INDEX ON &f TO bybal
? lastname, balance
SET FILTER TO &f > 5000
COUNT TO n
? n
SET FILTER TO
SUM &f TO n
? n
SELECT 2
USE orders
f = "amount"
? &f, cust->city, ALLTRIM("  both ") + "."
f = "phone"
SELECT cust
GO 3
? &f
DO Local_one
CLOSE DATABASES
DECLARE a[3]
? TYPE("a")
f = "phone"
? &f
RETURN

PROCEDURE Local_one
LOCAL f := "lastname", v := 3
? &f
RETURN

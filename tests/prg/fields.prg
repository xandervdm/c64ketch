* DISK: customer.dbf=samples/customer.dbf:3
* What kind of value, and what is in a table
LOCAL a[3], u
? VALTYPE("x"), VALTYPE(1), VALTYPE(.T.), VALTYPE(CTOD("")), VALTYPE(a), VALTYPE(u), VALTYPE(a[1])
? FIELDSIZE(1), FIELDDECI(1)
USE customer
DECLARE n[20], t[20], l[20], d[4]
? AFIELDS(n, t, l, d)
FOR i = 1 TO FCOUNT()
   ? n[i], t[i], l[i], FIELDDECI(i)
NEXT
? AFIELDS(n), AFIELDS("", t), FIELDSIZE(99), FIELD(0) == ""
SELECT 2
USE customer ALIAS again
x = "customer"
SELECT &x
? SELECT()

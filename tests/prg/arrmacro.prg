* DISK: customer.dbf=samples/customer.dbf:20 orders.dbf=samples/orders.dbf
* The name of an array in a macro, a name that is made of parts, and INDEX ON with the key in a text
DECLARE file1[3], file2[2], at1[2]
AFILL(file1, "-")
AFILL(file2, "+")
at1[2] = 3
f = "file1"
a = "at1"
&f[&a[2]] = "third"
? &f[3], file1[3], LEN(&f), &f[&a[2]] + "!"
f = "file"
? LEN(&f.1), LEN(&f.2), &f.2[1]
f = "file2"
&f[1] = &f[1] + "x"
STORE 8 TO &f[2], z
? file2[1], file2[2], z
x = "z"
&x = 9
? z
USE customer
key = "UPPER(lastname)"
INDEX ON &key TO one
? lastname
key = " upper( City ) "
name = "two"
INDEX ON &key TO &name
? city
USE orders
key = "amount"
INDEX ON &key TO three
? amount
key = "DTOS(day)"
INDEX ON &key TO ("fo" + "ur")
? day
key = "UPPER(name"
BEGIN SEQUENCE
   INDEX ON &key TO five
RECOVER
   ? MESSAGE()
END
key = "amount * -1"
BEGIN SEQUENCE
   INDEX ON &key TO five
RECOVER
   ? MESSAGE()
END

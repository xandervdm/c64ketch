* DISK: customer.dbf=samples/customer.dbf:20
* FILE()
? FILE("customer.dbf"), FILE("CUSTOMER"), FILE("customer.64x"), FILE("nothing")
USE customer
REPLACE city WITH "Here"
? FILE("cname.64x"), TRIM(city)
INDEX ON UPPER(lastname) TO cname
? FILE("cname.64x"), TRIM(lastname), TRIM(city)
SKIP
? FILE(TRIM(lastname) + ".64x"), TRIM(lastname)
CLOSE DATABASES
USE customer INDEX cname
? TRIM(lastname), RECNO()
? FILE(12)

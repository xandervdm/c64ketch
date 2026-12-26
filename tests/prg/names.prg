* DISK: customer.dbf=samples/customer.dbf:5
* File names that are the result of a calculation, while the texts before them go away and others move to their place
garbage = REPLICATE("q", 200)
n = TRIM("custo" + "mer  ")
z = REPLICATE("z", 250)
garbage = 1
USE (n)
garbage = REPLICATE("r", 200)
n = TRIM("first" + "ix  ")
z = REPLICATE("z", 250)
garbage = 1
INDEX ON UPPER(lastname) TO (n)
? FILE("firstix.64x"), lastname
SET INDEX TO
garbage = REPLICATE("s", 200)
n = TRIM("first" + "ix  ")
z = REPLICATE("z", 250)
garbage = 1
SET INDEX TO (n)
? FILE(n + ".64x"), lastname

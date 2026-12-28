* DISK: customer.dbf=samples/customer.dbf:20 orders.dbf=samples/orders.dbf
* ALIAS(), INDEXKEY(), NEXTKEY(): KETCH.EXTRA
? "[" + ALIAS() + "]", "[" + INDEXKEY(0) + "]"
USE customer
INDEX ON UPPER(lastname) TO one
? ALIAS(), INDEXKEY(0), INDEXKEY(1), "[" + INDEXKEY(2) + "]"
SELECT 2
USE orders ALIAS bills
INDEX ON day TO two
? ALIAS(), ALIAS(1), "[" + ALIAS(3) + ALIAS(99) + "]", INDEXKEY(0)
SET ORDER TO 0
? "[" + INDEXKEY(0) + "]", INDEXKEY(1)
area = ALIAS(1)
SELECT &area
? lastname
KEYBOARD "ab"
? NEXTKEY(), NEXTKEY(), INKEY(), INKEY(), LASTKEY()

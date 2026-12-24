* DISK: customer.dbf=samples/customer.dbf
* A filter that calls a function that moves in the table, which calls the filter ...: no crash
USE customer
n = 0
SET FILTER TO Rec()
GO TOP
? "back"
FUNCTION Rec
n = n + 1
? n
IF n < 60
SKIP
ENDIF
RETURN .T.

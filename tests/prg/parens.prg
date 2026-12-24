* DISK: customer.dbf=samples/customer.dbf
* Statements with ( behind them, and a function called alone
n = 3
file = "customer"
IF (n = 3) .AND. (n < 4)
   ? "if"
ELSEIF (n = 4)
   ? "never"
ENDIF
DO WHILE (n > 0)
   n = n - 1
ENDDO
? (n), (1 + 2) * 3
USE (file)
GO (n + 4)
SKIP (2)
? RECNO()
Say("alone")
REPLICATE("x", 3)
DO CASE
CASE (n = 0)
   ? "case"
ENDCASE
? Paren()
FUNCTION Say
PARAMETERS t
? t
RETURN .T.
FUNCTION Paren
RETURN (7)

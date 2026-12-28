* DISK: customer.dbf=samples/customer.dbf:5
* A variable with the name of a field: FOR and STORE work on the variable. (The loop went on for ever)
CREATE TABLE new (code C(4), n N(5))
APPEND BLANK
REPLACE n WITH 7
FOR n = 1 TO 3
   ? M->n, n
NEXT
FOR n = 3 TO 1 STEP -2
   ? M->n, n
NEXT
? M->n, n
DO Inside
USE

PROCEDURE Inside
LOCAL i
FOR i = 1 TO 2
   FOR n = i TO 2
      ? i, M->n
   NEXT
NEXT
RETURN

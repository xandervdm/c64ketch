* DISK: customer.dbf=samples/customer.dbf:3 orders.dbf=samples/orders.dbf:3 cust1.dbf=samples/customer.dbf:3 cust22.dbf=samples/customer.dbf:3 readme=README.md a.b.c=README.md
* STR(): no room for all decimals gives fewer, no room for the number gives stars
? STR(123.456, 5, 2) + "|" + STR(123.456, 6, 3) + "|" + STR(123.456, 4, 2) + "|" + STR(123.456, 3, 2) + "|" + STR(123.456, 2, 2) + "|"
? STR(9.996, 4, 3) + "|" + STR(9.996, 3, 2) + "|" + STR(9.96, 2, 1) + "|" + STR(9.96, 1, 1) + "|"
? STR(-1.25, 4, 2) + "|" + STR(-1.25, 3, 2) + "|" + STR(-1.25, 1, 2) + "|" + STR(0.55, 1, 2) + "|" + STR(5, 3, 2) + "|" + STR(5, 8, 2) + "|"
* ADIR(): * and ? anywhere, more than one *
DECLARE names[20]
? ADIR() - ADIR("KETCH.*"), ADIR("*.*") = ADIR(), ADIR("*") = ADIR(), ADIR("*.*", names) = ADIR()
DO Show WITH "*.dbf"
DO Show WITH "CUST*"
DO Show WITH "CUST?.DBF"
DO Show WITH "cust??.dbf"
DO Show WITH "CUST*.*"
DO Show WITH "*R*.D?F"
DO Show WITH "*E*M*"
DO Show WITH "??????"
DO Show WITH "*.B.*"
DO Show WITH "CUSTOMER.DBF"
DO Show WITH "CUSTOMER.DB"
DO Show WITH "CUSTOMER.DBFX"
DO Show WITH "**F"
DO Show WITH "*.*F"
DO Show WITH "NO*"
DO Show WITH ""

PROCEDURE Show(p)
LOCAL i, n := ADIR(p, names)
ASORT(names, 1, n)
? p + ":", LTRIM(STR(n)) + " "
FOR i = 1 TO n
   ?? names[i] + " "
NEXT
RETURN

* DISK: customer.dbf=samples/customer.dbf
* The table is in memory as a whole. The texts need its room, while a change is not saved yet
USE customer
INDEX ON UPPER(lastname) TO names
REPLACE city WITH "changed"
first = RECNO()
a = ""
b = ""
c = ""
FOR i = 1 TO 250
   a = a + "a"
   b = b + "b"
   c = c + "c"
NEXT
PUBLIC p1, p2, p3, p4, p5, p6, p7, p8, p9, q1, q2, q3, q4, q5, q6, q7, q8, q9
p1 = a + "1"
p2 = a + "2"
p3 = a + "3"
p4 = a + "4"
p5 = a + "5"
p6 = a + "6"
p7 = a + "7"
p8 = a + "8"
p9 = a + "9"
? RECNO() = first, TRIM(city), TRIM(lastname)
q1 = a + "1"
q2 = a + "2"
q3 = a + "3"
q4 = a + "4"
q5 = a + "5"
q6 = a + "6"
? RECNO() = first, TRIM(city), TRIM(lastname)
SKIP
? TRIM(lastname)
? RIGHT1(p1) + RIGHT1(p5) + RIGHT1(p9) + RIGHT1(q6), LEN(b + "x"), LEN(c)
REPLACE city WITH "second"
SEEK "SMITH"
? TRIM(lastname), RECNO()
GO first
? TRIM(city)
FUNCTION RIGHT1
PARAMETERS t
RETURN SUBSTR(t, LEN(t), 1)

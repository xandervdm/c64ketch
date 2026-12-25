* DISK: customer.dbf=samples/customer.dbf:20
* CREATE, COPY, APPEND FROM, ERASE, RENAME, ZAP, ADIR()
LOCAL n, i, f
? FILE("stock.dbf"), ADIR("*.DBF"), ADIR("CUST*"), ADIR("nothing"), ADIR("customer.dbf")
CREATE TABLE stock (code C(6), name C(20), stock N(5), price N 8 2, ordered D, active L)
? FCOUNT(), LASTREC(), FILE("stock.dbf"), ADIR("*.DBF")
FOR i = 1 TO 3
   APPEND BLANK
   REPLACE code WITH "A" + STR(i, 1), name WITH "Article" + STR(i, 2), stock WITH i * 10, price WITH i * 1.25, active WITH i <> 2
NEXT
DELETE
INDEX ON UPPER(code) TO stock
* The records of another table, with other fields
f = "more"
CREATE TABLE (f) (price N(6, 1), code C(4), extra C(3), name C(30))
APPEND BLANK
REPLACE code WITH "B1", price WITH 9.9, extra WITH "xyz", name WITH "A name that is too long for it"
APPEND BLANK
REPLACE code WITH "B2", price WITH 100
USE stock INDEX stock
APPEND FROM more
? SELECT(), LASTREC()
GO TOP
DO WHILE .NOT. EOF()
   ? RECNO(), code, name, stock, price, ordered, active, DELETED()
   SKIP
ENDDO
SEEK "B1"
? FOUND(), name
APPEND FROM more FOR price > 50
? LASTREC()
* Copies: all, some fields, a scope
COPY TO copy1
COPY TO copy2 FIELDS name, code FOR price > 5
GO 2
COPY TO copy3 NEXT 2
COPY STRUCTURE TO copy4
COPY STRUCTURE EXTENDED TO struct
? ADIR("*.DBF")
FOR i = 1 TO 4
   USE ("copy" + STR(i, 1))
   ? i, FCOUNT(), LASTREC(), FIELD(1)
NEXT
USE copy1
GO 3
? code, DELETED()
USE copy2
? name, code
USE copy3
? code
* A table from a structure
USE struct
LIST_IT()
REPLACE field_name WITH "part", field_len WITH 8
CREATE part FROM struct
? FCOUNT(), LASTREC(), FIELD(1), FIELD(4)
CREATE empty
? FCOUNT(), LASTREC(), FIELD(1), FIELD(4)
USE
* Files
ERASE struct.dbf
RENAME copy4.dbf TO other.dbf
COPY FILE other.dbf TO again.dbf
DECLARE names[20]
n = ADIR("*.DBF", names)
ASORT(names, 1, n)
FOR i = 1 TO n
   ?? names[i] + " "
NEXT
* ZAP
USE stock INDEX stock
ZAP
? LASTREC(), EOF()
APPEND BLANK
REPLACE code WITH "Z"
SEEK "Z"
? FOUND(), LASTREC()
ERASE stock.dbf

FUNCTION list_it
DO WHILE .NOT. EOF()
   ? field_name, field_type, field_len, field_dec
   SKIP
ENDDO
GO TOP
RETURN .T.

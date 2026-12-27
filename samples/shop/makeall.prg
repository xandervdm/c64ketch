* Make the tables that are not there yet. (tools/mkshop.py makes the example with the same fields)
* It shows: CREATE TABLE, with the fields and their kinds: C text, N number (length, decimals), D date, L yes or no
PROCEDURE MakeAll
IF .NOT. FILE("settings.dbf")
   CREATE TABLE settings (name C(30), line1 C(30), line2 C(30), phone C(20), taxno C(20), bank C(30), taxname C(5), taxrate N(5, 2), inclusive L, days N(3), nextinv N(6), nextquote N(6), foot C(60))
   APPEND BLANK
   REPLACE name WITH "My shop", taxname WITH "GST", taxrate WITH 15, inclusive WITH .T., days WITH 20, nextinv WITH 1001, nextquote WITH 101, foot WITH "Thank you for your order."
   USE
ENDIF
IF .NOT. FILE("customer.dbf")
   CREATE TABLE customer (number N(6), name C(30), contact C(25), street C(30), town C(30), phone C(18), days N(3), note C(40), since D, last D, owes N(10, 2))
   USE
ENDIF
IF .NOT. FILE("article.dbf")
   CREATE TABLE article (code C(10), descr C(30), unit C(6), price N(9, 2), cost N(9, 2), stock N(8, 2), minimum N(8, 2), supplier C(25), taxed L)
   USE
ENDIF
IF .NOT. FILE("invoice.dbf")
   CREATE TABLE invoice (number N(6), kind C(1), day D, custno N(6), name C(30), due D, ref C(20), net N(10, 2), tax N(10, 2), total N(10, 2), paid N(10, 2), first N(6), lines N(3), state C(1))
   USE
ENDIF
IF .NOT. FILE("line.dbf")
   CREATE TABLE line (kind C(1), number N(6), text C(47), qty N(8, 2), price N(9, 2), article N(5))
   USE
ENDIF
IF .NOT. FILE("payment.dbf")
   CREATE TABLE payment (invoice N(6), day D, custno N(6), name C(30), amount N(10, 2), how C(10))
   USE
ENDIF
RETURN

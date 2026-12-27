* Change the customer that Find shows. The GETs work on the fields themselves
PROCEDURE Change
LOCAL old := lastname, new
@ 5, 4 SAY "Name     " GET lastname VALID .NOT. EMPTY(lastname)
@ 6, 4 SAY "First    " GET firstname
@ 7, 4 SAY "Company  " GET company
@ 8, 4 SAY "City     " GET city
@ 9, 4 SAY "Country  " GET country
@ 10, 4 SAY "Phone    " GET phone
@ 13, 4 SAY "Active   " GET active PICTURE "Y"
@ 23, 2 CLEAR TO 23, 77
@ 23, 2 SAY "RETURN goes through the fields, RUN/STOP leaves."
READ
new = lastname
IF .NOT. new == old
   * A new name must also go into the orders of this customer, or they would lose each other
   SELECT orders                        && the orders have the name too
   REPLACE name WITH new FOR name == old
   SELECT customer
ENDIF
RETURN

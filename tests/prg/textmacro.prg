* DISK: customer.dbf=samples/customer.dbf:20 orders.dbf=samples/orders.dbf
* A macro in a text, and in the name of a file; TEXT; and a macro that is no name
who = "Smith"
n = 5
? "Dear &who", "&who..dbf", '&who,', [&who.&who.], "&n", "&nobody", "R&D", "a & b", "a && b"
part = "omer"
USE cust&part
? LASTREC(), FCOUNT()
name = "customer"
USE &name..dbf ALIAS cust
? cust->city
SET FILTER TO city = "&who" .OR. lastname = "&who"
GO TOP
? lastname
SET FILTER TO
TEXT
To: &who.

   * this is not a comment ;
	&& and neither is this
ENDTEXT
? "behind it"
DO Local_one
* Only the first name in the text counted, without a message
USE orders
f = "paid .AND. amount > 800"
BEGIN SEQUENCE
   COUNT TO n FOR &f
   ? "wrong:", n
RECOVER
   ? MESSAGE()
END
f = "amount * 2"
? TYPE(f), TYPE("amount")
BEGIN SEQUENCE
   ? &f
RECOVER
   ? MESSAGE()
END
f = "amount   "
? &f
a_very_long_name = 1
f = "a_very_long_name"
? &f, TYPE(f)
f = "a_very_long_name + 1"
? TYPE(f)
f = "a_very_long_name+1"
? TYPE(f)
RETURN

PROCEDURE Local_one
LOCAL who := "Jones"
? "It is &who."
RETURN

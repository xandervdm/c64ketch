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
* More than a name: see condition.prg
USE orders
f = "amount * 2"
? TYPE(f), TYPE("amount"), &f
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

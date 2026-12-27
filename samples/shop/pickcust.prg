* Choose a customer: _cust is his number, 0: none. With his name, and when he has to pay
PROCEDURE PickCust
LOCAL c[3], s
_cust = 0
s = Line("Customer: the first letters of the name, or the number:", 20)
IF LASTKEY() = 27
   RETURN
ENDIF
SELECT 2
USE customer
DO Order WITH "custname", "name"
* A number, or the first letters of a name
IF VAL(s) > 0
   SET ORDER TO 0
   DO FindNo WITH VAL(s)
   SET ORDER TO 1
ELSEIF .NOT. EMPTY(s)
   SET SOFTSEEK ON
   SEEK UPPER(s)
   SET SOFTSEEK OFF
   IF EOF()
      GO BOTTOM
   ENDIF
ENDIF
c[1] = "number"
c[2] = "name"
c[3] = "town"
DO Title WITH "Which customer?"
DO Keys WITH "RETURN: this one   + and - for a page   RUN/STOP: none", ""
IF LASTREC() > 0
   DBEDIT(2, 0, 21, 79, c)
   IF LASTKEY() = 13
      DO TakeCust
   ENDIF
ELSE
   DO Warn WITH "There are no customers yet. Enter them first."
ENDIF
USE
SELECT 1
RETURN

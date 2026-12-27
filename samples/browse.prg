* A list of all customers, or some of them
* It shows: SET FILTER to see only some records, and a list that waits when the screen is full
PROCEDURE Browse
LOCAL key, n := 0
DO Title WITH "BROWSE"
key = Ask("(A)ll customers, those that (O)we money, or (N)ot active?", "AON")
* From here on only the records count for which the condition is true: GO TOP and SKIP pass over the others
DO CASE
CASE key = "O"
   SET FILTER TO balance > 0
CASE key = "N"
   SET FILTER TO .NOT. active
CASE key = " "
   RETURN
ENDCASE
GO TOP
DO Heading
DO WHILE .NOT. EOF()
   IF ROW() > 21                                && the screen is full
      IF Ask("RETURN for more, RUN/STOP to leave", CHR(13)) = " "
         EXIT
      ENDIF
      DO Heading
   ENDIF
   ? IIF(DELETED(), "*", " ") + lastname, firstname, city, balance, since
   n = n + 1
   SKIP
ENDDO
* At the end of the table; not if the user stopped before
IF EOF()
   Ask(LTRIM(STR(n)) + " customers. Press RETURN.", CHR(13))
ENDIF
SET FILTER TO
RETURN

* The top of each page
PROCEDURE Heading
DO Title WITH "BROWSE"
@ 3, 0 SAY " Name             First        City              Balance Since"
RETURN

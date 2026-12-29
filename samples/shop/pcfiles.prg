* Files for the PC: articles, customers, invoices and payments as text, for a spreadsheet or for the bookkeeper
* Each line is a record, with commas between the fields. docs/SAMPLES.md tells which fields there are
* It shows: COPY TO ... DELIMITED, with some of the fields and some of the records
PARAMETERS shop
LOCAL choice := 1
SET PROCEDURE TO common
DO Start WITH "Files for the PC", IIF(PCOUNT() > 0, shop, "")
SET DELETED ON                                  && quotes that were deleted are still in the table
PUBLIC _from, _to
_to = DATE()
_from = _to - DAY(_to) + 1                      && the first day of this month
DO WHILE .T.
   DO Title WITH ""
   @ 3, 4 SAY "Text files that a spreadsheet can read. They are written on this disk."
   @ 5, 28 TO 12, 51
   @ 6, 30 PROMPT "(A)rticles          "
   @ 7, 30 PROMPT "(C)ustomers         "
   @ 8, 30 PROMPT "(I)nvoices          "
   @ 9, 30 PROMPT "(P)ayments          "
   @ 11, 30 PROMPT "(L)eave             "
   DO Tell WITH "Press the letter in brackets, or use the cursor keys and RETURN"
   MENU TO choice
   IF choice = 0 .OR. choice = 5
      EXIT
   ENDIF
   DO WriteFile WITH (choice)
ENDDO
RUN shop WITH "5" + _shop

* Files for the PC: articles, customers, invoices and payments as text, for a spreadsheet or for the bookkeeper.
* And back: articles, prices of a supplier, and customers
* Each line is a record, with commas between the fields. docs/SHOP.md tells which fields there are
* This part is always in memory, and reading customers in needs a lot of that. So it is small, and the menu is in pcmenu.prg
* It shows: COPY TO ... DELIMITED, with some of the fields and some of the records; and APPEND FROM ... DELIMITED in readfile.prg
PARAMETERS shop
LOCAL choice := 1
SET PROCEDURE TO common
DO Start WITH "Files for the PC", IIF(PCOUNT() > 0, shop, "")
SET DELETED ON                                  && quotes that were deleted are still in the table
PUBLIC _from, _to
DECLARE _at[20]                                 && see checkin.prg
_to = DATE()
_from = _to - DAY(_to) + 1                      && the first day of this month
DO WHILE .T.
   choice = PcMenu(choice)
   DO CASE
   CASE choice = 0
      EXIT
   CASE choice < 5
      DO WriteFile WITH (choice)
   OTHERWISE
      DO ReadFile WITH choice = 5
   ENDCASE
ENDDO
RUN shop WITH "5" + _shop

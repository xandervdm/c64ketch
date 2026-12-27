* Everything that is different for each business
PROCEDURE Settings
* A table with one record: a simple way to remember what the user chooses
USE settings
DO Title WITH "Settings"
@ 3, 4 SAY "Name of the business  " GET name VALID .NOT. EMPTY(name)
@ 4, 4 SAY "Address               " GET line1
@ 5, 4 SAY "                      " GET line2
@ 6, 4 SAY "Phone                 " GET phone
@ 7, 4 SAY "Bank account          " GET bank
@ 9, 4 SAY "Name of the tax       " GET taxname
@ 9, 40 SAY "for example GST or VAT"
@ 10, 4 SAY "Percentage            " GET taxrate RANGE 0, 99
@ 11, 4 SAY "Tax number            " GET taxno
@ 12, 4 SAY "Prices with tax (Y/N) " GET inclusive PICTURE "Y"
@ 12, 40 SAY "N: the tax comes on top of the prices"
@ 14, 4 SAY "Days to pay           " GET days RANGE 0, 365
@ 15, 4 SAY "Next invoice number   " GET nextinv RANGE 1, 999999
@ 16, 4 SAY "Next quote number     " GET nextquote RANGE 1, 999999
@ 18, 4 SAY "Text under an invoice"
@ 19, 4 GET foot
DO Tell WITH "RETURN: next field.  SHIFT + RETURN: ready.  RUN/STOP: leave"
READ
DO Save WITH ""
_shop = TRIM(name)
USE
RETURN

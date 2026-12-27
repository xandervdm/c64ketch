* Print the invoice of order no; 0: ask which one
* It shows: printing at places on the page. The same @ ... SAY as on the screen, but a page has 66 lines
PROCEDURE Invoice(no)
IF no = 0
   DO Title WITH "INVOICE"
   @ 4, 4 SAY "Order number:" GET no PICTURE "999999"
   READ
ENDIF
SELECT orders
* LOCATE reads the orders one after another until the condition is true
LOCATE FOR number = no
IF .NOT. FOUND()
   IF no <> 0
      Ask("There is no such order. Press RETURN.", CHR(13))
   ENDIF
   RETURN
ENDIF
SELECT customer
SEEK UPPER(orders->name)                        && the customer of this order: SEEK is quick, because there is an index on the name
IF .NOT. PrintTo("invoice.prn")
   RETURN
ENDIF
* With SET DEVICE TO PRINT, @ ... SAY works on paper: line 0 to 65, column 0 to 79
SET DEVICE TO PRINT
@ 2, 8 SAY "KETCH TRADING LTD"
@ 3, 8 SAY REPLICATE("-", 60)
@ 8, 8 SAY TRIM(firstname) + " " + lastname
@ 9, 8 SAY company
@ 10, 8 SAY city
@ 11, 8 SAY country
@ 15, 8 SAY "INVOICE " + LTRIM(STR(orders->number))
@ 15, 47 SAY "Date  "
@ 15, PCOL() SAY orders->day
@ 18, 8 SAY "Your order of " + DTOC(orders->day)
@ 18, 56 SAY Money(orders->amount)
@ 19, 56 SAY REPLICATE("-", 12)
@ 20, 8 SAY "To pay, VAT included"
@ 20, 56 SAY Money(orders->amount)
@ 24, 8 SAY IIF(orders->paid, "Paid. Thank you!", "Please pay before " + DTOC(orders->day + terms) + ".")
SET DEVICE TO SCREEN
EJECT                                           && the page is ready
SET PRINTER TO                          && closes the file, if it was one
RETURN

* On paper, or in a file. First everything is read, and then printed: that saves loading parts of the runtime
PROCEDURE DocPrint
LOCAL k := Ask("On (P)aper, or to a (F)ile?", "PF"), a[4], b[3], account, thanks, number_, i, l
IF k = " "
   RETURN
ENDIF
DO Tell WITH "One moment ..."
DO Totals
* What must be on it: from the settings, and from the customer. Into variables, so that the tables can be closed again
USE settings
a[1] = name
a[2] = line1
a[3] = line2
a[4] = IIF(EMPTY(phone), "", "Phone " + phone)
account = TRIM(bank)
thanks = TRIM(foot)
number_ = TRIM(taxno)
USE customer
DO FindNo WITH _cust
STORE "" TO b[1], b[2], b[3]
IF number = _cust
   b[1] = contact
   b[2] = street
   b[3] = town
ENDIF
USE
* To a file with its own name, for example i1001.txt. An old one is replaced
IF k = "F"
   ERASE (LOWER(_kind) + LTRIM(STR(_no)) + ".txt")
   SET PRINTER TO (LOWER(_kind) + LTRIM(STR(_no)) + ".txt")
ELSEIF .NOT. ISPRINTER()
   DO Warn WITH "There is no printer."
   RETURN
ENDIF
DO Tell WITH "Printing ..."
SET DEVICE TO PRINT                             && from here on @ ... SAY is a place on paper
FOR i = 1 TO 4
   @ 1 + i, 4 SAY a[i]
NEXT
IF .NOT. EMPTY(number_)
   @ 6, 4 SAY _taxname + " number " + number_
ENDIF
@ 2, 52 SAY UPPER(IIF(_total < 0, "Credit note", KindName(_kind))) + " " + LTRIM(STR(_no))
@ 3, 52 SAY "Date    " + DTOC(_day)
IF .NOT. EMPTY(_ref)
   @ 4, 52 SAY "Ref.    " + _ref
ENDIF
@ 10, 4 SAY _name
FOR i = 1 TO 3
   @ 10 + i, 4 SAY b[i]
NEXT
@ 16, 4 SAY "Code       Description                   Quantity           Price     Amount"
@ 17, 4 SAY REPLICATE("-", 76)
l = 18                                          && the line on the page
FOR i = 1 TO _n
   @ l, 4 SAY LEFT(_t[i], 10) + " " + SUBSTR(_t[i], 11, 30) + STR(_q[i], 8, 2) + " " + SUBSTR(_t[i], 41, 6) + STR(_p[i], 9, 2) + STR(ROUND(_q[i] * _p[i], 2), 11, 2)
   l = l + 1
NEXT
@ l, 4 SAY REPLICATE("-", 76)
IF .NOT. _incl
   @ l + 1, 45 SAY "Together"
   @ l + 1, 68 SAY Money(_net)
   @ l + 2, 45 SAY _taxname + " " + LTRIM(STR(_rate, 6, 2)) + "%"
   @ l + 2, 68 SAY Money(_tax)
   l = l + 2
ENDIF
@ l + 1, 45 SAY "TOTAL"
@ l + 1, 68 SAY Money(_total)
IF _incl .AND. _tax <> 0
   @ l + 2, 45 SAY _taxname + " in the total"
   @ l + 2, 68 SAY Money(_tax)
ENDIF
l = l + 5
IF _kind = "I" .AND. _total > 0
   @ l, 4 SAY "Please pay before " + DTOC(_due) + IIF(EMPTY(account), ".", " to account " + account + ".")
   l = l + 2
ENDIF
@ l, 4 SAY thanks
SET DEVICE TO SCREEN
EJECT
SET PRINTER TO
RETURN

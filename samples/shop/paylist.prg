* The payments, the last one at the bottom
PROCEDURE PayList
* A list to look at only: DBEDIT() without a function of our own
LOCAL c[6], h[6]
DO Open WITH "payment"
IF LASTREC() = 0
   USE
   DO Warn WITH "There are no payments yet."
   RETURN
ENDIF
GO BOTTOM
c[1] = "invoice"
c[2] = "day"
c[3] = "name"
c[4] = "amount"
c[5] = "how"
h[1] = "Invoice"
h[2] = "Date"
h[3] = "Customer"
h[4] = "Amount"
h[5] = "How"
DO Title WITH "Last payments"
DO Keys WITH "+ and - for a page, HOME, CLR   RUN/STOP: leave", "A mistake? Enter it again with a minus: -100"
DBEDIT(2, 0, 21, 79, c, "", "", h)
USE
RETURN

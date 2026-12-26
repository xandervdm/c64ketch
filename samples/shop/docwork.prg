* What was chosen in the list: a new quote or invoice, or look at one
PROCEDURE DocWork
LOCAL k
_old = 0                                        && the record of a quote that is changed
_quote = 0                                       && the record of the quote that an invoice is made of
IF EMPTY(_taxname)                              && only when they are needed: opening a table takes a 1541 seconds
   USE settings
   _rate = taxrate
   _incl = inclusive
   _days = days
   _taxname = TRIM(taxname) + IIF(EMPTY(taxname), "tax", "")
   _nexti = nextinv
   _nextq = nextquote
   USE
ENDIF
IF _do = "R"
   DO DocLoad
   k = DocLines(.F.)
   DO CASE
   CASE k = "P"
      DO DocPrint
      RETURN
   CASE k = "E"                                 && change a quote
      _old = _rec
   CASE k = "I"                                 && an invoice of a quote
      IF _state = "D" .AND. Ask("There is an invoice of this quote already. Another one (Y/N)?", "YN") <> "Y"
         RETURN
      ENDIF
      _quote = _rec
      IF EMPTY(_ref)
         _ref = "Quote " + LTRIM(STR(_no))
      ENDIF
      _kind = "I"
      _no = 0
      _day = DATE()
      _due = _day + _days
      DO CustOf WITH _cust
   CASE k = "C"                                 && a credit note: an invoice with less than nothing
      FOR k = 1 TO _n
         _q[k] = 0 - _q[k]
      NEXT
      _ref = "Credit for " + LTRIM(STR(_no))
      _no = 0
      _day = DATE()
      _due = DATE()
   OTHERWISE
      RETURN
   ENDCASE
ELSE
   _kind = _do
   _no = 0
   _n = 0
   _ref = ""
   _day = DATE()
   DO PickCust
   IF _cust = 0
      RETURN
   ENDIF
ENDIF
IF DocLines(.T.) = "S"
   DO DocSave
   IF Ask(KindName(_kind) + " " + LTRIM(STR(_no)) + " is saved. Print it now (Y/N)?", "YN") = "Y"
      DO DocPrint
   ENDIF
ENDIF
RETURN

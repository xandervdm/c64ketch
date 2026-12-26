* Quotes and invoices. One of them is in memory while it is made or shown:
*    _kind Q or I, _no its number (0: not yet), _day, _cust, _name, _due, _ref, and _n lines. For each line:
*    _t[] the text (code 10, description 30, unit 6, taxed 1), _q[] how many, _p[] the price, _r[] the record of the article or 0
* A line that is saved never moves in its table, so an invoice only notes where its first line is. No index is needed.
PARAMETERS shop
SET PROCEDURE TO common
DO Start WITH "Quotes and invoices", IIF(PCOUNT() > 0, shop, "")
PUBLIC _do, _rec, _rate, _incl, _days, _taxname, _nexti, _nextq
PUBLIC _kind, _no, _day, _cust, _name, _due, _ref, _n, _net, _tax, _total, _old, _quote, _show, _state, _first
DECLARE _t[15], _q[15], _p[15], _r[15]
SET DELETED ON
_taxname = ""                                   && the settings are not read yet: see DocWork
_rec = 0
DO WHILE .T.
   _do = ""
   DO DocList
   IF EMPTY(_do)
      EXIT
   ENDIF
   DO DocWork
ENDDO
RUN shop WITH "3" + _shop

FUNCTION KindName(k)
RETURN IIF(k = "Q", "Quote", "Invoice")

* What it comes to. The tax is in the prices, or comes on top of them: see the settings
PROCEDURE Totals
LOCAL i, a, with := 0.00
_total = 0.00
FOR i = 1 TO _n
   a = ROUND(_q[i] * _p[i], 2)
   _total = _total + a
   IF SUBSTR(_t[i], 47, 1) = "T"
      with = with + a
   ENDIF
NEXT
IF _incl
   _tax = with - ROUND(with / (1 + _rate / 100), 2)
   _net = _total - _tax
ELSE
   _net = _total
   _tax = ROUND(with * _rate / 100, 2)
   _total = _net + _tax
ENDIF
RETURN

FUNCTION Money(x)
RETURN TRANSFORM(x, "9,999,999.99")

* The same for a number that is known already
PROCEDURE CustOf(n)
SELECT 2
USE customer
DO FindNo WITH n
IF number = n
   DO TakeCust
ENDIF
USE
SELECT 1
RETURN

PROCEDURE TakeCust
_cust = number
_name = TRIM(name)
_due = _day + IIF(days > 0, days, _days)
RETURN

* The customers are in the order of their numbers in the file, and some can be missing: so it is here or a little before.
* No index may be in use: SET ORDER TO 0
PROCEDURE FindNo(n)
GO MAX(MIN(n, LASTREC()), 1)
DO WHILE number > n .AND. .NOT. BOF()
   SKIP -1
ENDDO
RETURN

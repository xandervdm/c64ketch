* The list of all quotes and invoices; the last one is at the bottom. What the user wants to do comes in _do, and with which in _rec
PROCEDURE DocList
* c: the fields, h: what stands above them, p: a picture for each
LOCAL c[7], h[7], p[7]
BEGIN SEQUENCE
   USE invoice
RECOVER
   RUN shop WITH "M" + _shop                    && a disk from before there were invoices: it makes the table
END
IF _rec > 0
   GO MIN(_rec, LASTREC())
ELSE
   GO BOTTOM
ENDIF
c[1] = "kind"
c[2] = "number"
c[3] = "day"
c[4] = "name"
c[5] = "total"
c[6] = "paid"
h[1] = ""
h[2] = "No"
h[3] = "Date"
h[4] = "Customer"
h[5] = "Total"
h[6] = "Paid"
STORE "" TO p[1], p[2], p[3], p[5], p[6]
p[4] = REPLICATE("X", 24)                      && so that all of them fit in 80 characters
DO Title WITH ""
DO ListHelp
DBEDIT(2, 0, 21, 79, c, "ListKey", p, h)
IF _do = "R"                                    && what DocWork needs, while the table is open
   _kind = kind
   _no = number
   _day = day
   _cust = custno
   _name = TRIM(name)
   _due = due
   _ref = TRIM(ref)
   _n = lines
   _first = first
   _state = state
ENDIF
USE
RETURN

* The keys, at the bottom
PROCEDURE ListHelp
DO Keys WITH "New (Q)uote   New (I)nvoice   RETURN: look, print   (F)ind   (S)how only ...", "(D)elete a quote   + and - for a page, HOME, CLR   RUN/STOP: leave"
RETURN

* DBEDIT() calls this for every key that does not move the bar. 0: leave the list, 1: go on, 2: show all of it again
FUNCTION ListKey(what, col)
LOCAL k := LASTKEY(), s, n
IF what < 4
   RETURN 1
ENDIF
IF k = 27
   RETURN 0
ENDIF
k = IIF(k = 13, "R", UPPER(CHR(k)))
IF EOF() .AND. k $ "RFD"
   RETURN 1
ENDIF
_rec = RECNO()
DO CASE
CASE k $ "QIR"
   _do = k
   RETURN 0
CASE k = "F"
   s = UPPER(Line("Number, or a part of the name:", 20))
   IF .NOT. EMPTY(s)
      DO Tell WITH "Looking ..."
      n = VAL(s)                                && a number, or 0 if it is a name
      GO TOP
      IF n > 0
         LOCATE REST FOR number = n
      ELSE
         LOCATE REST FOR s $ UPPER(name)
      ENDIF
      IF .NOT. FOUND()
         GO _rec
         DO Warn WITH "Not found."
      ENDIF
   ENDIF
* Only some of them. The filter must work after this function has ended: so with _show, not with the LOCAL s
CASE k = "S"
   s = Ask("Show (Q)uotes, (I)nvoices, what is not (P)aid, what is too (L)ate, or (A)ll?", "QIPLA")
   DO CASE
   CASE s = "Q" .OR. s = "I"
      _show = s
      SET FILTER TO kind = _show
   CASE s = "P"
      SET FILTER TO kind = "I" .AND. paid <> total
   CASE s = "L"
      SET FILTER TO kind = "I" .AND. paid < total .AND. due < DATE()
   CASE s = "A"
      SET FILTER TO
   ENDCASE
   GO BOTTOM
   DO ListHelp
   RETURN 2
CASE k = "D"
   IF kind <> "Q"
      DO Warn WITH "An invoice can't be deleted. Make a credit note: RETURN, and then C."
   ELSEIF Ask("Delete quote " + LTRIM(STR(number)) + " for good (Y/N)?", "YN") = "Y"
      DELETE
      GO BOTTOM
      DO ListHelp
      RETURN 2
   ENDIF
OTHERWISE
   RETURN 1
ENDCASE
DO ListHelp
RETURN 1

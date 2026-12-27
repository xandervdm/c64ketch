* The bank lends up to 5,000 gold
PROCEDURE Bank
LOCAL k, n, why := ""
DO WHILE .T.
   CLEAR
   DO Bar WITH "The bank"
   @ 4, 10 SAY "You owe us " + Gold(_debt) + " gold. It grows by 3% every ten days."
   @ 6, 10 SAY "(P)ay back"
   @ 7, 10 SAY "(B)orrow, up to 5,000 together"
   DO Say WITH why + "Press the letter in brackets. RUN/STOP: leave"
   why = ""
   k = Key("PB")
   IF k = " "
      RETURN
   ENDIF
   * The most that is possible: what you have or owe, or up to 5,000 together
   n = MAX(IIF(k = "P", MIN(_cash, _debt), 5000 - _debt), 0)
   IF n > 0
      n = Number(IIF(k = "P", "How much? You can pay ", "How much? You can have ") + LTRIM(STR(n)), n, n)
   ELSE
      why = IIF(k = "B", "No more than 5,000. ", IIF(_debt = 0, "You owe nothing. ", "You have no gold. "))
   ENDIF
   IF k = "P"
      n = 0 - n
   ENDIF
   _cash = _cash + n
   _debt = _debt + n
   DO Note WITH IIF(n = 0, 75, 750), 6, "T"
ENDDO

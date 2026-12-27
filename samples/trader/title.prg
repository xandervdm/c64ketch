* The first screen. Gives N: a new game, C: go on with the one that was kept, L: leave
FUNCTION Title
LOCAL k, x, u, kept
kept = FILE("voyage.dbf")
DO ShipData WITH 1
SET COLOR TO W+/B, N/W, B
CLEAR
SET COLOR TO GR+/B
@ 2, 22 TO 6, 57 DOUBLE
@ 4, 26 SAY "S E V E N   H A R B O U R S"
SET COLOR TO W+/B
@ 8, 12 SAY "Buy where it is cheap, sail, and sell where it is dear."
@ 9, 12 SAY "You have 180 days, a small ship, and a debt to the bank."
IF kept
   @ 21, 20 SAY "(N)ew voyage      (C)ontinue the old one"
ELSE
   @ 21, 34 SAY "(N)ew voyage"
ENDIF
@ 23, 16 SAY "(H)ow to play      (B)est captains      (L)eave"
SET COLOR TO W+/BG
@ 17, 0 CLEAR TO 19, 79
@ 17, 6 SAY "~  ~~     ~    ~~   ~     ~  ~~    ~     ~~  ~    ~    ~~"
@ 18, 2 SAY "~~    ~   ~~     ~     ~~    ~    ~~   ~     ~   ~~     ~    ~~"
SET COLOR TO W+/B
x = 0
DO WHILE .T.
   u = SECONDS() + 0.07
   x = IIF(x > 270, 0, x + 1)
   DO Ship WITH x, 98 + IIF(x % 24 < 12, 0, 1), 2
   k = INKEY()
   DO WHILE SECONDS() < u .AND. k = 0           && the speed of the ship: some 20 seconds from left to right
      k = INKEY()
   ENDDO
   IF k <> 0
      k = IIF(k = 27, "L", UPPER(CHR(k)))
      IF k $ "NLHB" .OR. (kept .AND. k = "C")
         EXIT
      ENDIF
   ENDIF
ENDDO
SPRITE(0)                                       && no sprites any more
DO CASE
CASE k = "H"
   DO Help
CASE k = "B"
   DO Best WITH "", 0
CASE k = "C"
   DO Restore
ENDCASE
RETURN k

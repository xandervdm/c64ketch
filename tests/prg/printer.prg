* DISK: customer.dbf=samples/customer.dbf:20
* The printer: tests/session.py looks at what it got. This is what stays on the screen
? "row", PROW(), PCOL(), ISPRINTER()
SET PRINT ON
? "Both", 12, 3.50
?? " more"
SET CONSOLE OFF
? "only on paper", CTOD("25/12/2026"), .T.
SET CONSOLE ON
SET PRINT OFF
? "only here", PROW(), PCOL()
SET DEVICE TO PRINT
@ 5, 10 SAY "five"
@ 5, 2 SAY "before"
@ 7, 0 SAY 1234.5 PICTURE "9,999.99"
? "at", PROW(), PCOL()
@ 1, 0 SAY "next page"
SET DEVICE TO SCREEN
? "now", PROW(), PCOL()
EJECT
? "after EJECT", PROW(), PCOL()
x = SETPRC(3, 4)
? "SETPRC", PROW(), PCOL()

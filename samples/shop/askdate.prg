* The C64 doesn't know the date. The program asks it once, and then all parts know it: DATE()
PROCEDURE AskDate
LOCAL d := IIF(EMPTY(DATE()), CTOD("01/01/2027"), DATE())
DO Title WITH "The date"
@ 8, 24 SAY "What is the date today?" GET d VALID .NOT. EMPTY(d)
READ
DATE(d)
RETURN

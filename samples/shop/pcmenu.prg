* The menu of the files for the PC. 0: leave
FUNCTION PcMenu(choice)
DO Title WITH ""
@ 3, 10 SAY "Text files on this disk, that a spreadsheet can read and write"
@ 5, 24 TO 17, 55
@ 6, 26 SAY "Out of the shop"
@ 7, 28 PROMPT "(A)rticles              "
@ 8, 28 PROMPT "(C)ustomers             "
@ 9, 28 PROMPT "(I)nvoices              "
@ 10, 28 PROMPT "(P)ayments              "
@ 12, 26 SAY "Into the shop"
@ 13, 28 PROMPT "(N)ew articles, prices  "
@ 14, 28 PROMPT "(M)ore customers        "
@ 16, 28 PROMPT "(L)eave                 "
DO Tell WITH "Press the letter in brackets, or use the cursor keys and RETURN"
MENU TO choice
RETURN IIF(choice = 7, 0, choice)

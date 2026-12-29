* The menu that DBU begins with. In a file of its own: when a table is on the screen, it needs no memory
FUNCTION DbMenu(choice)
CLEAR
@ 0, 0 TO 2, 79
@ 1, 3 SAY "DBU"
@ 1, 56 SAY "for the tables on disk"
@ 5, 28 TO 14, 51
@ 6, 30 PROMPT "(O)pen a table      "
@ 7, 30 PROMPT "(N)ew table         "
@ 8, 30 PROMPT "(F)ields of a table "
@ 9, 30 PROMPT "(C)opy a file       "
@ 10, 30 PROMPT "(R)ename a file     "
@ 11, 30 PROMPT "(E)rase a file      "
@ 13, 30 PROMPT "(L)eave             "
@ 23, 1 SAY "Press a letter in brackets, or RETURN"
MENU TO choice
RETURN choice

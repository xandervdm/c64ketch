* A menu that starts other programs. They come back here, because they get the name of this one:
* see PARAMETERS and RUN in guess.prg, look.prg and dbu/dbu.prg
* RUN does not come back by itself: this program is gone then, and all memory is free for the other one
LOCAL choice
CLEAR
@ 0, 0 TO 2, 79
@ 1, 3 SAY "WHAT SHALL WE DO?"
@ 6, 30 PROMPT "(G)uess the number  "
@ 7, 30 PROMPT "(L)ook at a table   "
@ 8, 30 PROMPT "(D)BU: any table    "
@ 9, 30 PROMPT "(C)ustomers in DBU  "
@ 11, 30 PROMPT "(S)top              "
* A PROMPT is a choice; the letter in brackets chooses it at once. MENU TO waits, and gives the number of the choice
MENU TO choice
DO CASE
CASE choice = 1
   RUN guess WITH "menu"
CASE choice = 2
   RUN look WITH "menu"
CASE choice = 3
   RUN dbu WITH "menu"
CASE choice = 4
   RUN dbu WITH "menu;customer"                 && two values in one text: where to go back to, and which table
ENDCASE
CLEAR
? "Goodbye!"

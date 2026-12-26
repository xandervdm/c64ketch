* A menu that starts other programs. They come back here, because they get the name of this one:
* see PARAMETERS and RUN in guess.prg and look.prg
LOCAL choice
CLEAR
@ 0, 0 TO 2, 79
@ 1, 3 SAY "WHAT SHALL WE DO?"
@ 6, 30 PROMPT " Guess the number "
@ 7, 30 PROMPT " Look at a table  "
@ 9, 30 PROMPT " Stop             "
MENU TO choice
DO CASE
CASE choice = 1
   RUN guess WITH "menu"
CASE choice = 2
   RUN look WITH "menu"
ENDCASE
CLEAR
? "Goodbye!"

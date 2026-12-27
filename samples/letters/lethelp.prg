* How to play
* Only text; it is a file of its own so that it takes no memory during the game
PROCEDURE LetHelp
SET COLOR TO W+/N
CLEAR
SET COLOR TO GR+/N
@ 2, 6 SAY "How to play"
SET COLOR TO W+/N
@ 5, 6 SAY "A word appears, and letters fall from the sky. Shoot the letters"
@ 6, 6 SAY "of the word. Who has the whole word first, wins the round."
@ 8, 6 SAY "Every letter gives points: A 1, B 2, up to Z 26. The winner of a round"
@ 9, 6 SAY "gets 100 more. After five rounds the points decide."
@ 11, 6 SAY "Player 1: the keys A, D and the space bar, or a joystick in port 2"
@ 12, 6 SAY "Player 2: joystick in port 1, or the computer"
@ 14, 6 SAY "Level 1: the letters that you need are yellow"
@ 15, 6 SAY "Level 2: faster, and you can shoot letters that the other one has:"
@ 16, 6 SAY "         he loses them. He can do that to you too!"
@ 19, 6 SAY "With (W)ords you change the table of words: put in those of your school."
SET COLOR TO GR+/N
@ 22, 6 SAY "Press a key"
INKEY(0)
RETURN

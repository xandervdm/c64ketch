* A block for each round: in the colour of who won it, yellow for the one that is played now
PROCEDURE Rounds
LOCAL i, c
FOR i = 1 TO _rounds
   c = SUBSTR(_won, i, 1)
   DO CASE
   CASE c == "1"
      SET COLOR TO N/R+
   CASE c == "2"
      SET COLOR TO N/BG
   CASE i = _round
      SET COLOR TO N/GR+
   OTHERWISE
      SET COLOR TO W/N+
   ENDCASE
   @ 17, 52 + i * 4 SAY " " + STR(i, 1)
NEXT
RETURN

* Begin again: with the example, or with nothing. The settings stay as they are
PROCEDURE EmptyAll
LOCAL k
DO Title WITH "Example, or empty"
@ 4, 6 SAY "X  The example: a shop for boats, to look around and to try things"
@ 6, 6 SAY "E  Empty: no customers and no articles, to begin with your own"
SET COLOR TO R+/B
@ 9, 6 SAY "Both take away ALL customers and articles that are there now."
SET COLOR TO W+/B
@ 10, 6 SAY "The settings stay as they are."
k = Ask("X, E, or RUN/STOP to leave everything as it is?", "XE")
IF k <> " "
   IF UPPER(Line("Are you sure? Then type YES:", 3)) == "YES"
      DO NewData WITH k = "X"
      DO Warn WITH IIF(k = "X", "The example is there.", "Everything is empty.")
   ENDIF
ENDIF
RETURN

* Begin again: with the example, or with nothing. The settings stay as they are
PROCEDURE EmptyAll
LOCAL k
DO Title WITH "Example, or empty"
@ 4, 2 SAY "(X) The example: a shop for boats, to look around and to try things"
@ 6, 2 SAY "(E) Empty: no customers, articles or invoices, to begin with your own"
SET COLOR TO R+/B
@ 9, 2 SAY "Both take away ALL customers, articles and invoices that are there now."
SET COLOR TO W+/B
@ 10, 2 SAY "The settings stay as they are."
k = Ask("X, E, or RUN/STOP to leave everything as it is?", "XE")
IF k <> " "
   IF UPPER(Line("Are you sure? Then type YES:", 3)) == "YES"
      DO NewData WITH k = "X"
      DO Warn WITH IIF(k = "X", "The example is there.", "Everything is empty.")
      IF k = "E" .AND. FILE("excust.dbf")
         * Its own tables take 74 blocks of the 664 on a disk
         IF Ask("Do you need the example later? N gives more room on the disk (Y/N)", "YN") = "N"
            ERASE excust.dbf
            ERASE exart.dbf
            ERASE exinv.dbf
            ERASE exline.dbf
            ERASE expay.dbf
         ENDIF
      ENDIF
   ENDIF
ENDIF
RETURN

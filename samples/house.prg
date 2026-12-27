* Take deleted customers out of the file, and make the index again
PROCEDURE House
LOCAL n
DO Title WITH "HOUSEKEEPING"
SET ORDER TO 0                          && as they are in the file: quicker
COUNT TO n FOR DELETED()
SET ORDER TO 1
@ 5, 4 SAY LTRIM(STR(n)) + " deleted customers"
IF n > 0
   IF Ask("Take them out for good (Y/N)?", "YN") = "Y"
      @ 7, 4 SAY "Packing ..."
      PACK                                      && writes the whole table again, without the deleted records
   ENDIF
ENDIF
* The index follows all changes by itself. Making it again is only for when something went wrong
IF Ask("Make the index again (Y/N)?", "YN") = "Y"
   @ 8, 4 SAY "Indexing ..."
   REINDEX
   Ask("Ready. Press RETURN.", CHR(13))
ENDIF
RETURN

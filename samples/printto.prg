* Where should it be printed? .F. if the user doesn't want to, or if there is no printer
* SET PRINTER TO a name sends everything that is printed to that file, until SET PRINTER TO without a name
FUNCTION PrintTo(file)
LOCAL to := Ask("To the (P)rinter, or a text (F)ile on the disk?", "PF")
IF to = "F"
   SET PRINTER TO (file)
ELSEIF to = "P" .AND. .NOT. ISPRINTER()
   Ask("There is no printer. Press RETURN.", CHR(13))
   RETURN .F.
ENDIF
@ 23, 2 CLEAR TO 23, 77
@ 23, 2 SAY IIF(to = " ", "", "Printing ...")
RETURN to <> " "

* Are the fields in DBUTEMP all right? If not, it tells what is wrong, and that record is the current one
FUNCTION FdGood
* names has all names so far, with blanks between them: so $ finds one that is there twice
LOCAL names := " ", bad := "", n, size := 1, i
GO TOP
DO WHILE .NOT. EOF()
   n = TRIM(field_name)
   size = size + field_len
   IF EMPTY(n)
      bad = "A field has no name."
   ELSEIF " " + n + " " $ names
      bad = "Two fields with the name " + n + "."
   ELSEIF n < "A" .OR. n >= "["
      bad = n + ": a name begins with a letter."
   ELSEIF field_type = "C" .AND. (field_len < 1 .OR. field_len > 254)
      bad = n + ": a text is 1 to 254 long."
   ELSEIF field_type = "N" .AND. (field_len < 1 .OR. field_len > 10)
      bad = n + ": a number is 1 to 10 long."
   ELSEIF field_dec > 0 .AND. field_dec + 2 > field_len
      bad = n + ": too many decimals for this length."
   ELSEIF size > 512
      bad = "All fields together can be 511 long."
   ELSE
      FOR i = 2 TO LEN(n)
         IF .NOT. SUBSTR(n, i, 1) $ "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_"
            bad = n + ": only letters, digits and _."
         ENDIF
      NEXT
   ENDIF
   IF .NOT. EMPTY(bad)
      Ask(bad + " Press RETURN.", CHR(13))
      RETURN .F.
   ENDIF
   names = RIGHT(names, 200) + n + " "
   SKIP
ENDDO
RETURN .T.

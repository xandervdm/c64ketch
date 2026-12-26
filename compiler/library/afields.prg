* AFIELDS(names [, types [, lengths [, decimals]]]): what is in the table goes into arrays. Gives the number of fields.
* This is a part of C64 Ketch: the compiler adds it to a program that uses it.
FUNCTION AFields(names, types, lengths, decimals)
LOCAL i, n := FCOUNT()
FOR i = 1 TO n
   IF VALTYPE(names) = "A" .AND. i <= LEN(names)
      names[i] = FIELD(i)
   ENDIF
   IF VALTYPE(types) = "A" .AND. i <= LEN(types)
      types[i] = TYPE(FIELD(i))
   ENDIF
   IF VALTYPE(lengths) = "A" .AND. i <= LEN(lengths)
      lengths[i] = FIELDSIZE(i)
   ENDIF
   IF VALTYPE(decimals) = "A" .AND. i <= LEN(decimals)
      decimals[i] = FIELDDECI(i)
   ENDIF
NEXT
RETURN n

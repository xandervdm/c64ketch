* Delete the lines of INCOMING that can't be used. Returns how many
* It shows: finding the same key twice, with an index
FUNCTION LeaveOut(goods)
LOCAL key, last := "", bad := 0
* A code or a name that is there twice: only the last one counts. In the order of the index they stand together
IF goods
   INDEX ON UPPER(code) TO incoming
ELSE
   INDEX ON UPPER(name) TO incoming
ENDIF
GO BOTTOM
DO WHILE .NOT. BOF()
   key = UPPER(IIF(goods, code, name))
   IF EMPTY(key) .OR. key == last .OR. (goods .AND. UPPER(price) <> LOWER(price)) .OR. TRIM(key) == "NAME"
      bad = bad + 1                             && also without a code or name, and a line with headings: letters in the price
      DELETE
   ENDIF
   last = key
   SKIP -1
ENDDO
SET INDEX TO
ERASE incoming.64x
RETURN bad

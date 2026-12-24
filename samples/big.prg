* A loop over a big table, that doesn't fit in memory. big.dbf has 1,500 records.
CLEAR
USE big
? "big.dbf:", LASTREC(), "records. One moment ..."
start = SECONDS()
n = 0
total = 0
DO WHILE .NOT. EOF()
   IF active
      total = total + amount
      n = n + 1
   ENDIF
   SKIP
ENDDO
? "Active:", n
? "Total: ", total
? "Seconds:", SECONDS() - start

start = SECONDS()
? "Now an index on the name ..."
INDEX ON UPPER(name) TO big
? "Seconds:", SECONDS() - start
start = SECONDS()
SEEK "SM"
? "The first with SM:", FOUND(), name, city
? "Seconds:", SECONDS() - start
USE
RETURN

* A loop over a big table, that doesn't fit in memory. big.dbf has 1,500 records.
* It measures how long things take. On a stock 1541 the index takes some ten minutes; the numbers tell why a fast drive is nice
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

* An index costs time once; after that SEEK finds a name in a moment, without reading 1,500 records
start = SECONDS()
? "Now an index on the name ..."
INDEX ON UPPER(name) TO big
? "Seconds:", SECONDS() - start
start = SECONDS()
SEEK "SM"                                       && the index has capitals, so look for capitals. The first letters are enough
? "The first with SM:", FOUND(), name, city
? "Seconds:", SECONDS() - start
USE
RETURN

* Read the lines of the quote or invoice; DocList has noted the rest
PROCEDURE DocLoad
* The lines of one invoice stand behind each other in the table, so GO finds them without an index
LOCAL i
USE line
FOR i = 1 TO _n
   GO _first + i - 1
   _t[i] = text
   _q[i] = qty
   _p[i] = price
   _r[i] = article
NEXT
USE
RETURN

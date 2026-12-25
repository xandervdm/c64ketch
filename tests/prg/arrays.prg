* DISK: customer.dbf=samples/customer.dbf:20
* Arrays: DECLARE, PUBLIC, LOCAL and STATIC ones, elements everywhere, and the functions for them
PUBLIC all[3]
DECLARE a[5], b[2 + 1]
LOCAL loc[4], i, last := 5
FOR i = 1 TO last
   a[i] = i * i
NEXT
? "a:", a[1], a[2], a[last], LEN(a), LEN(b), a[1 + 1] + a[a[2]]
b[1] = "text"
b[2] := CTOD("25/12/2026")
b[3] = .T.
? "b:", b[1], b[2], b[3], b[1] + "!", b[2] + 7
all[2] = "everywhere"
STORE 7 TO a[2], i, loc[3]
? "store:", a[2], i, loc[3]
DO Change WITH a, a[1]
? "changed:", a[1], a[5], Sum(a)
? "function:", First(b), all[3]
? "static:", Count(), Count(), Count()
FOR i = 1 TO 40
   DO Many
NEXT
? "again and again:", i
* A text that is made while others move
loc[1] = "x"
FOR i = 1 TO 200
   loc[1] = LEFT(loc[1] + CHR(65 + i % 26), 20)
   loc[2] = REPLICATE("junk", 30)
NEXT
? "texts:", LEN(loc[1]), LEN(loc[2]), RIGHT(loc[1], 5)
DECLARE names[20], money[4]
USE customer
i = 0
DO WHILE .NOT. EOF()
   i = i + 1
   names[i] = TRIM(lastname)
   SKIP
ENDDO
ASORT(names)
? "sorted:", names[1], names[2], names[19], names[20]
? "scan:", ASCAN(names, "Smith"), ASCAN(names, "Sm"), ASCAN(names, "Nobody"), ASCAN(names, 12), ASCAN(names, "Smith", 19)
SUM balance, 1 TO money[1], money[2]
COUNT TO money[3] FOR balance > 1000
AVERAGE balance TO money[4]
? "totals:", money[1], money[2], money[3], money[4]
AFILL(money, 0)
AFILL(money, 1.5, 2, 2)
? "fill:", money[1], money[2], money[3], money[4]
ACOPY(a, money, 2, 3)
? "copy:", money[1], money[2], money[3], money[4]
ACOPY(a, money, 1, 9, 4)
? "copy:", money[3], money[4]
ADEL(a, 2)
? "del:", a[1], a[2], a[4]
AINS(a, 1)
a[1] = 0
? "ins:", a[1], a[2], a[5]
DECLARE n[7]
n[1] = 3
n[2] = -2.5
n[3] = 10
n[4] = 0
n[5] = 3
n[6] = 1.25
n[7] = -100
ASORT(n, 2)
? "numbers:", n[1], n[2], n[3], n[4], n[5], n[6], n[7]
s = [brackets] + ["too"]
? s, [again]
? a[6]
RETURN

PROCEDURE Change
PARAMETERS list, one
list[1] = list[1] + 100
list[LEN(list)] = "last"
one = 0
all[3] = LEN(list)
RETURN

FUNCTION Sum(list)
LOCAL i, total := 0
FOR i = 1 TO LEN(list) - 1
   total = total + list[i]
NEXT
RETURN total

FUNCTION First
PARAMETERS list
RETURN list[1]

FUNCTION Count
STATIC kept[2], started := .F.
IF .NOT. started
   AFILL(kept, 0)
   started = .T.
ENDIF
kept[2] = kept[2] + 1
RETURN kept[2]

PROCEDURE Many
LOCAL x[30], k
FOR k = 1 TO 3
   DECLARE y[40]
   y[40] = k
NEXT
x[30] = "z"
RETURN

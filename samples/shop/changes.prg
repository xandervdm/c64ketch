* What the programs of the shop use that change the tables: SET PROCEDURE TO changes. Always in memory. It isn't in common.prg, because
* pcfiles.prg needs that room

* The keys that can be used, in the two lines at the bottom
PROCEDURE Keys(s, t)
@ 23, 0 CLEAR
@ 23, 2 SAY s
@ 24, 2 SAY t
RETURN

* Everything to the disk. If that doesn't work nothing is lost: the user can make room, and it is tried again
PROCEDURE Save(index)
LOCAL ok := .F., bad := .F.
DO WHILE .NOT. ok
   BEGIN SEQUENCE
      COMMIT
      ok = .T.
   RECOVER
      bad = .T.
      DO Warn WITH "NOT SAVED: " + MESSAGE() + "."
   END
ENDDO
IF bad .AND. .NOT. EMPTY(index)
   SET INDEX TO (index)                         && it is closed after such an error
ENDIF
RETURN

* The customers are in the order of their numbers in the file, and some can be missing: so it is here or a little before.
* No index may be in use: SET ORDER TO 0
PROCEDURE FindNo(n)
GO MAX(MIN(n, LASTREC()), 1)
DO WHILE number > n .AND. .NOT. BOF()
   SKIP -1
ENDDO
RETURN

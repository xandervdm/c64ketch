* DISK: customer.dbf=samples/customer.dbf
* The condition of LOCATE uses a LOCAL that is gone: CONTINUE says so
USE customer
DO Find WITH "Smith"
CONTINUE

PROCEDURE Find(who)
    LOCATE FOR lastname = who
    ? FOUND(), RECNO()
    DO More
    ? FOUND()

PROCEDURE More
    LOCAL a := 5, b := 6
    CONTINUE

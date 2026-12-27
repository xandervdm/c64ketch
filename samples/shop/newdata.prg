* All tables new, except the settings: with the example, or empty
PROCEDURE NewData(example)
DO Tell WITH "One moment ..."
ERASE customer.dbf
ERASE custname.64x
ERASE article.dbf
ERASE artcode.64x
ERASE invoice.dbf
ERASE line.dbf
ERASE payment.dbf
IF example
   IF FILE("excust.dbf") .AND. FILE("exart.dbf") && the tables of the example are on the disk with another name
      COPY FILE excust.dbf TO customer.dbf
      COPY FILE exart.dbf TO article.dbf
      COPY FILE exinv.dbf TO invoice.dbf
      COPY FILE exline.dbf TO line.dbf
      COPY FILE expay.dbf TO payment.dbf
   ELSE
      DO Warn WITH "The example isn't on this disk."
   ENDIF
ENDIF
DO MakeAll
RETURN

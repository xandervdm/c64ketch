* Find a value in field f; next: the next one with the value of the last time. A text can be anywhere in the field
PROCEDURE DbFind(f, new)
* _sf and _sv keep the field and the value for (N)ext
LOCAL old := RECNO()
IF new
   _sv = DbValue(f, "Find in " + f + ":")
   IF LASTKEY() = 27
      RETURN
   ENDIF
   _sf = f
   DO Tell WITH "Looking ..."
   IF _sf == _ix
      SEEK _sv                                  && the quick way
      IF FOUND()
         RETURN
      ENDIF
   ENDIF
   GO TOP
ELSE
   IF EMPTY(_sf)
      Ask("Use (F)ind first. Press RETURN.", CHR(13))
      RETURN
   ENDIF
   DO Tell WITH "Looking ..."
   SKIP
ENDIF
* A text: is it somewhere in the field? Something else must be the same. REST: from here to the end
IF TYPE(_sf) = "C"
   LOCATE REST FOR _sv $ UPPER(&_sf)
ELSE
   LOCATE REST FOR &_sf = _sv
ENDIF
IF .NOT. FOUND()
   GO old
   Ask(IIF(new, "Not found.", "No more.") + " Press RETURN.", CHR(13))
ENDIF
RETURN

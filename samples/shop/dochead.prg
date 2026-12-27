* The date, when to pay, and what the customer wants to see on it
PROCEDURE DocHead
* The form has its own variables, so RUN/STOP in the first field changes nothing
LOCAL r := LEFT(_ref + SPACE(20), 20), d := _day, u := _due
@ 2, 0 CLEAR TO 2, 79
@ 2, 0 SAY "Date" GET d VALID .NOT. EMPTY(d)
IF _kind = "I"
   @ 2, 18 SAY "To pay before" GET u VALID .NOT. EMPTY(u)
ENDIF
@ 2, 45 SAY "Reference" GET r
DO Tell WITH "RETURN: next field.  RUN/STOP: leave"
READ
_day = d
_due = u
_ref = TRIM(r)
RETURN

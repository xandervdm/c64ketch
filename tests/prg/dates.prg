* Calculating with dates, and the small functions that came with them
? "2026:", CTOD("25/12/2026") + 7, CTOD("01/01/2027") - 1, 30 + CTOD("15/02/2027")
? "leap:", CTOD("28/02/2028") + 1, CTOD("28/02/2028") + 2, CTOD("28/02/2100") + 1, CTOD("28/02/2000") + 1
? "years:", CTOD("01/01/2026") + 365, CTOD("01/01/2026") - 10000, CTOD("01/01/2026") + 10000
? "days:", CTOD("25/12/2026") - CTOD("01/01/2026"), CTOD("01/01/2026") - CTOD("25/12/2026")
? "days:", CTOD("01/01/2100") - CTOD("01/01/1900"), CTOD("29/02/2028") - CTOD("29/02/2028")
? "days:", CTOD("01/03/2028") - CTOD("28/02/2028"), CTOD("01/03/2027") - CTOD("28/02/2027")
d = CTOD("31/12/2026")
d = d + 1
? "d + 1:", d, "- 1:", d - 1, "+ 1.7:", d + 1.7
d = d - 1
? "d - 1:", d
DO Local_one
* A date that isn't there stays so
e = CTOD("  /  /    ")
? "empty: [" + DTOC(e + 5) + "]", EMPTY(e + 5), YEAR(e), MONTH(e), DAY(e), DOW(e)
? "parts:", YEAR(d), MONTH(d), DAY(d), YEAR(d) * 2
? "dow:", DOW(CTOD("25/12/2026")), DOW(CTOD("26/12/2026")), DOW(CTOD("27/12/2026")), DOW(CTOD("01/01/1900"))
? "later:", d < d + 1, d + 1 > d, d = CTOD("31/12/2026")
? "max:", MAX(3, 7), MAX(7.25, 3), MIN(3, -2.5), MAX(CTOD("01/01/2026"), d), MIN(2, 2.00)
? "round:", ROUND(2.345, 2), ROUND(-2.345, 2), ROUND(2.5, 0), ROUND(12, 2), ROUND(0.21 * 19.99, 2)
? "left: [" + LEFT("Ketch", 3) + "] [" + RIGHT("Ketch", 3) + "] [" + LEFT("ab", 9) + "] [" + RIGHT("ab", 9) + "]"
? "mod:", MOD(17, 5), MOD(25, 7) + 1
s = "sailing"
? "both:", LEFT(s, LEN(s) - 3), RIGHT(LEFT(s, 4), 2)
RETURN

PROCEDURE Local_one
LOCAL x
x = CTOD("28/02/2027")
x = x + 1
? "local:", x
RETURN

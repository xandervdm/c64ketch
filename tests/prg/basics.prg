* Numbers, texts, logic: what the language must do before anything else
? "Hello from Ketch"
? 5, -3, 1.50, .5
? 2 + 3 * 4, (2 + 3) * 4, 10 - 4 - 3
? 0.10 + 0.20, 1.5 + 2, 100 - 0.01
? 1.25 * 0.5, 19.99 * 3, -7 * 6
? 10 / 4, 1 / 3, 1 / 3 * 3, 100 / 8, -10 / 4
? 17 % 5, 7.5 % 2
? 2000000000 - 1
? 123456.78 * 1.15
? 65535 * 32767
a = "Smith"
? a = "Sm", "Sm" = a, a == "Sm", a == "Smith", a <> "Jones", a = ""
? "mit" $ a, "x" $ a, "a" < "b", "B" < "a", "ab" > "a"
? 1 < 2, 2 <= 2, 3 > 4, -1 < 1, 1.5 = 1.50, -5 > -6, 2 >= 3, 1 # 2
? .T. .AND. .NOT. .F., .T. .AND. .F. .OR. .T., !.T.
? 'single', [brackets], "a" + "b" + "c"
? LEN(a), LEN(""), SUBSTR(a, 2, 3), SUBSTR(a, 4), SUBSTR(a, -2), SUBSTR(a, 9) + "|"
? UPPER(a), LOWER(a), "[" + TRIM("x  ") + "]", "[" + LTRIM("  x") + "]", "[" + SPACE(3) + "]"
? STR(5), STR(5, 3), STR(3.14159, 6, 2), STR(1234, 3), STR(2.5), "[" + STR(-0.5, 5, 1) + "]"
? CHR(65), ASC("A"), VAL("12.50") + 1, VAL("  -3x"), VAL("abc"), ABS(-4)
? AT("th", a), AT("z", a), REPLICATE("ab", 3), REPLICATE("-", 5), INT(7.9), INT(-7.9)
STORE 7 TO x, y, z
? x, y, z
? IIF(x = 7, "seven", 1/0)
?
?? "same ", "line"

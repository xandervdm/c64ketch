FUNCTION part_g(n)
   STATIC times := 0
   times = times + 1
   IF n = 0
      RETURN "ran " + LTRIM(STR(times)) + " times"
   ENDIF
   IF part_f(n) <> n * n
      RETURN "wrong"
   ENDIF
RETURN part_g(n - 1)

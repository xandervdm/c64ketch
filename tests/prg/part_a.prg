* Without PROCEDURE at the beginning: this is part_a
PARAMETERS n, text
PRIVATE inner
inner = "inner"
keep = "kept"
menu = "menu" + LTRIM(STR(n))
text = "changed by part_a"
DO Say WITH inner
DO Local2
RETURN

PROCEDURE Local2
   ? "local2 sees", inner

FUNCTION Helper(t)
RETURN t + "-helped"

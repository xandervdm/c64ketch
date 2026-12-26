* STUFF(text, from, n, new): takes n characters out, and puts another text in their place
* This is a part of C64 Ketch: the compiler adds it to a program that uses it.
FUNCTION Stuff(s, from, n, new)
RETURN LEFT(s, from - 1) + new + SUBSTR(s, from + n)

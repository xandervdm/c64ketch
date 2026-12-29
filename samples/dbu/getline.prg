* Ask for a line of text at the bottom. RUN/STOP gives an empty text
FUNCTION GetLine(s, old, size)
LOCAL v := LEFT(old + SPACE(size), size)
DO Tell WITH s
@ 23, LEN(s) + 2 GET v PICTURE "@K!"
READ
RETURN IIF(LASTKEY() = 27, "", TRIM(LTRIM(v)))

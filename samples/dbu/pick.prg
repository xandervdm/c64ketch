* Choose a file: gives its name, or an empty text
FUNCTION Pick(pattern, title)
* ADIR() gives the names of the files that fit the pattern
LOCAL names[41], n := ADIR(pattern, names)
CLEAR
@ 0, 0 TO 2, 79
@ 1, 3 SAY title
IF n = 0
   Ask("There is no such file on this disk. Press RETURN.", CHR(13))
   RETURN ""
ENDIF
ASORT(names, 1, MIN(n, 40))
@ 4, 28 TO 5 + MIN(n, 16), 51
DO Tell WITH "Cursor keys, + and - for a page, or a letter. RETURN: this one. RUN/STOP: none"
n = ACHOICE(5, 29, 4 + MIN(n, 16), 50, names)
RETURN IIF(n = 0, "", names[MAX(n, 1)])

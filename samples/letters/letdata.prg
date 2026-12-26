* The pictures of the gun and the bullet to $FF40 and $FF80 (the line of the printer), and the sprites. Two letters are one byte
PROCEDURE LetData
LOCAL a, b, i
a = "AABIAAAABIAAAABIAAAADMAAAADMAAAADMAAAADMAAAAHOAAABPPIAADPPMAAHMDOAAHIBOAAHMDOAAPPPPABPPPPIBJJJJIBPPPPIAAAAAAAAAAAAAAAAAAAAAAAA"
b = "AABIAAAADMAAAADMAAAADMAAAADMAAAADMAAAABIAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA"
FOR i = 0 TO 62
   POKE(65344 + i, (ASC(SUBSTR(a, i * 2 + 1, 1)) - 65) * 16 + ASC(SUBSTR(a, i * 2 + 2, 1)) - 65)
   POKE(65408 + i, (ASC(SUBSTR(b, i * 2 + 1, 1)) - 65) * 16 + ASC(SUBSTR(b, i * 2 + 2, 1)) - 65)
NEXT
FOR i = 0 TO 1                                  && 0, 1: the guns, 2, 3: the bullets
   POKE(53240 + i, 253)
   POKE(53242 + i, 254)
   POKE(53287 + i, IIF(i = 0, 10, 3))
   POKE(53289 + i, IIF(i = 0, 10, 3))
NEXT
POKE(53271, 0)
POKE(53277, 0)
POKE(53275, 0)
POKE(53276, 0)
POKE(54296, 12)                                 && sound: a triangle that fades out
POKE(54277, 9)
POKE(54278, 0)
POKE(54272, 0)
RETURN

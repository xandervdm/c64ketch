* TONE(frequency, ticks): a sound; 18 ticks are a second
* This is a part of C64 Ketch: the compiler adds it to a program that uses it.
FUNCTION Tone(freq, ticks)
LOCAL r := INT(MIN(freq, 3800) * 17.03), until := SECONDS() + ticks / 18
POKE(54296, 15)
POKE(54277, 0)
POKE(54278, 240)
POKE(54272, r % 256)
POKE(54273, INT(r / 256))
POKE(54276, 17)                         && a triangle
DO WHILE SECONDS() < until
ENDDO
POKE(54276, 16)
RETURN 0

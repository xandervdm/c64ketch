* How to play. A file of its own: it takes no memory while the game goes on
PROCEDURE Help
SET COLOR TO W+/B, N/W, B
CLEAR
SET COLOR TO GR+/B
@ 1, 4 SAY "How to play"
SET COLOR TO W+/B
@ 3, 4 SAY "Every harbour has goods that are cheap there, and goods that it pays"
@ 4, 4 SAY "well for. Prices change a little every time, but the pattern stays:"
@ 5, 4 SAY "remember it."
@ 7, 4 SAY "Sometimes you hear that a harbour needs something badly. It then pays"
@ 8, 4 SAY "twice as much, until you have been there."
@ 10, 4 SAY "At sea there are storms and pirates. A ship at 0% sinks, so have it"
@ 11, 4 SAY "repaired in time. Guns help against pirates."
@ 13, 4 SAY "Every harbour has a yard, but only Port Ashby and Kingsmouth have a"
@ 14, 4 SAY "bank. A debt grows by 3% every ten days."
@ 16, 4 SAY "A bigger ship holds more: that is how you get rich. After 180 days"
@ 17, 4 SAY "your gold, your cargo and the ship are counted, and the debt goes off."
@ 19, 4 SAY "Tired? (K)eep saves the voyage on the disk, and you go on another day."
DO Say WITH "Press a key."
INKEY(0)
RETURN

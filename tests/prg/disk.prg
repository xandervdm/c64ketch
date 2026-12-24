* Procedures in other files: DO name uses name.prg, a file on the disk, loaded when it is called
SET PROCEDURE TO part_lib
PUBLIC keep, menu
LOCAL i, mine := "mine"
? Double(4), "from the one that stays"
DO part_a WITH 5, mine
? mine
? keep, menu, "texts of code that may be gone"

* a function in a file of its own, also inside an expression, and one that comes with another file
? part_f(3) + part_f(4) * 2, Helper("x")

* one calls another, which calls the first again
? part_g(4)

* again and again, both fit
FOR i = 1 TO 20
   IF part_f(i) <> i * i
      ? "wrong", i
   ENDIF
NEXT
? "done"
DO part_a WITH 1, @mine

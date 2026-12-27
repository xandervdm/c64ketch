# The same program in BASIC, TRSE and Ketch

Two small programs, each written in more than one language, to see what they look like. The listings do the same thing; none has been made longer than needed.

- **BASIC V2** is in every C64. It is slow, and everything beyond text goes with `POKE`.
- **TRSE** (Turbo Rascal) is a Pascal-like language with its own editor. It makes real machine code: it is by far the fastest of the three, and people write demos and action games in it.
- **Ketch** is Clipper for the C64. Its programs run faster than BASIC, but slower than machine code. Tables, forms, exact numbers, sprites and sound are part of the language.

## 1 A ball that follows the joystick

It moves over the whole screen, and the button makes a sound.

**BASIC V2**

```basic
10 V=53248:S=54272
20 FOR I=0 TO 62:POKE 832+I,0:NEXT
30 FOR I=0 TO 7:READ A:POKE 832+I*3,A:NEXT
40 POKE 2040,13:POKE V+39,7:POKE V+21,1
50 POKE S+24,15:POKE S+5,9:POKE S+6,0
60 X=150:Y=100:PRINT CHR$(147)
70 J=PEEK(56320)
80 IF (J AND 4)=0 AND X>3 THEN X=X-4
90 IF (J AND 8)=0 AND X<309 THEN X=X+4
100 IF (J AND 1)=0 AND Y>3 THEN Y=Y-4
110 IF (J AND 2)=0 AND Y<189 THEN Y=Y+4
120 P=X+24
130 POKE V+16,-(P>255):POKE V,P AND 255:POKE V+1,Y+50
140 IF (J AND 16)=0 THEN POKE S+1,58:POKE S+4,16:POKE S+4,17
150 GET A$:IF A$="" THEN 70
160 POKE V+21,0
170 DATA 60,126,255,255,255,255,126,60
```

**TRSE**

```pascal
program Ball;
@use "screen/screen"
var
    x : integer = 150;
    y : byte = 100;
    ball : array[63] of byte = (
        60,0,0, 126,0,0, 255,0,0, 255,0,0,
        255,0,0, 255,0,0, 126,0,0, 60,0,0,
        0,0,0, 0,0,0, 0,0,0, 0,0,0, 0,0,0, 0,0,0, 0,0,0,
        0,0,0, 0,0,0, 0,0,0, 0,0,0, 0,0,0, 0,0,0);
begin
    memcpy(#ball, 0, $0340, 63);            // the picture to memory
    setspriteloc(0, $0D, 0);                // $0D * 64 = $0340
    SPRITE_COLOR[0] := yellow;
    SPRITE_BITMASK := %00000001;
    while (true) do
    begin
        Screen::WaitForVerticalBlank();
        joystick(2);
        if (joystickleft = 1) then if (x > 3) then x := x - 4;
        if (joystickright = 1) then if (x < 309) then x := x + 4;
        if (joystickup = 1) then if (y > 3) then y := y - 4;
        if (joystickdown = 1) then if (y < 189) then y := y + 4;
        spritepos(x + 24, y + 50, 0);
    end;
end.
```

(Without the sound: that would be five `poke`s to the sound chip, as in BASIC. This listing was written from the documentation of TRSE and has not been compiled yet: if something in it is wrong, please tell.)

**Ketch**

```ketch
LOCAL x := 150, y := 100
CLEAR
SHAPE(1)
SHAPE(1, 1, "  ####")
SHAPE(1, 2, " ######")
SHAPE(1, 3, "########")
SHAPE(1, 4, "########")
SHAPE(1, 5, "########")
SHAPE(1, 6, "########")
SHAPE(1, 7, " ######")
SHAPE(1, 8, "  ####")
DO WHILE INKEY() = 0
   x = MIN(MAX(x + JOY(2, "X") * 4, 0), 312)
   y = MIN(MAX(y + JOY(2, "Y") * 4, 0), 192)
   SPRITE(1, x, y, 7)
   IF JOY(2, "F")
      SOUND(880, 4)
   ENDIF
ENDDO
SPRITE(0)
```

In BASIC you must know that 53264 has the ninth bit of the place of each sprite, and that 832 is 13 * 64. In TRSE the language knows the sprites, but you still arrange the memory. In Ketch you see the ball in the source, and the
loop says what happens.

## 2 Who owes us money?

The customers with a balance above 5,000, in the order of their names, and the total. This is what Ketch was made for.

**BASIC V2.** The names and amounts stand in a sequential file, because BASIC knows no tables:

```basic
10 DIM N$(200),B(200)
20 OPEN 2,8,2,"CUSTOMERS,S,R"
30 INPUT#2,A$,A:S=ST
40 IF A>5000 THEN N=N+1:N$(N)=A$:B(N)=A
50 IF S=0 THEN 30
60 CLOSE 2:IF N=0 THEN END
70 FOR I=1 TO N:A$=N$(I):A=B(I):J=I-1
80 IF J>0 THEN IF N$(J)>A$ THEN N$(J+1)=N$(J):B(J+1)=B(J):J=J-1:GOTO 80
90 N$(J+1)=A$:B(J+1)=A:NEXT
100 FOR I=1 TO N:PRINT N$(I);TAB(20);B(I):T=T+B(I):NEXT
110 PRINT "TOTAL";TAB(20);INT(T*100+.5)/100
```

**TRSE** has nothing for tables or sorting: you would write the reading, the sorting and the numbers with decimals yourself. That isn't what it is for.

**Ketch**

```ketch
USE customer
INDEX ON UPPER(lastname) TO custname
SET FILTER TO balance > 5000
SUM balance TO total
GO TOP
DO WHILE .NOT. EOF()
   ? lastname, TRANSFORM(balance, "99,999.99")
   SKIP
ENDDO
? "Total           ", TRANSFORM(total, "99,999.99")
```
```output
Ahmed             5,280.00
Andersson         6,600.00
Chen              5,430.60
Kim               6,025.00
Larsen            7,340.00
Müller            9,870.25
Walker            5,150.00
Wilson            8,120.00
Young            12,000.00
Total            65,815.85
```

The table is a normal `.dbf` file with all other fields of the customers in it, which a spreadsheet can open. The index stays on the disk: the next time there is nothing to sort, and `SEEK "SMI"` finds Smith at once.
The amounts are exact, to the cent. A form to change a customer would be five more lines.

## When to choose which?

| You want | Take |
|---|---|
| to try something quickly on the C64 itself | BASIC |
| a fast action game, scrolling, a demo with raster effects | TRSE, or assembler |
| customers, stock, invoices, a club, a collection, with forms and lists in 80 columns | Ketch |
| a puzzle, a trading game, a quiz, an adventure, or an arcade game with some sprites | Ketch, if you like short sources |

What Ketch costs: a program is at least some 135 blocks on the disk and takes a stock 1541 about 90 seconds to load, because the whole language comes along.

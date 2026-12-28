# How a quick game is made: Cargo Cove

Cargo Cove is a maze chase game: a boat collects crates between islands, and pirates hunt it: four at first, five from level 3 on. [SAMPLES.md](SAMPLES.md#cargo-cove) tells how to play it.
This document tells how it is made. First you write a small version yourself, with one boat and one pirate. Then you see what the real one does more, and why.

You need no experience with games. You should know the first half of the [tutorial](TUTORIAL.md): variables, loops and procedures.

**The steps:** [1 A sea](#1-a-sea) · [2 A boat](#2-a-boat) · [3 A pirate](#3-a-pirate) · [4 From small to real](#4-from-small-to-real) · [5 The time of a turn](#5-the-time-of-a-turn) ·
[6 Many pirates](#6-many-pirates) · [7 Steering that feels good](#7-steering-that-feels-good) · [8 Cargo](#8-cargo) · [9 Who touches whom](#9-who-touches-whom) · [10 A sea by chance](#10-a-sea-by-chance) ·
[11 Change it yourself](#11-change-it-yourself)

---

## 1 A sea

Make a folder for this game, and put the files of the first three steps in it. The first one draws the sea.

```ketch
* file: smallsea.prg
* A small sea: 5 crossings wide and 3 high. # is land, a dot is water
PROCEDURE SmallSea
LOCAL m[7], r, c, line, col
m[1] = "###########"
m[2] = "#.........#"
m[3] = "#.#.###.#.#"
m[4] = "#.#.....#.#"
m[5] = "#.#.###.#.#"
m[6] = "#.........#"
m[7] = "###########"
SET COLOR TO W+/B
CLEAR
SET COLOR TO W+/G
FOR r = 1 TO 7
   line = INT((r - 1) * 1.5) + 1                && where this line of the map begins on the screen
   FOR c = 1 TO 11
      IF SUBSTR(m[r], c, 1) = "#"
         col = INT((c - 1) * 1.5) * 2
         @ line, col CLEAR TO line + IIF(r % 2 = 0, 1, 0), col + IIF(c % 2 = 0, 3, 1)
      ENDIF
   NEXT
NEXT
SET COLOR TO W+/B
* The four directions: 1 up, 2 left, 3 down, 4 right
PUBLIC _look[4], _go[4], _mx[4], _my[4]
FOR r = 1 TO 4
   _look[r] = VAL(SUBSTR("-40 -1 80  2", r * 3 - 2, 3))        && is there land? Look here
   _go[r] = IIF(r = 1, -120, IIF(r = 2, -3, IIF(r = 3, 120, 3)))   && the next crossing is there
   _mx[r] = IIF(r = 2, -3, IIF(r = 4, 3, 0))    && points in a turn, across
   _my[r] = IIF(r = 1, -3, IIF(r = 3, 3, 0))    && and down
NEXT
RETURN
```

**The map** is text, so you can see it and change it. In it a crossing is one character, and so is what is between two of them. On the screen a crossing is 16 by 16 points: the size of a boat. Land between two of them is only 8 wide. That is why there is `* 1.5` in it.

**The four arrays** at the end are the heart of the game. A direction is a number from 1 to 4: up, left, down, right. The arrays tell what it means, so nobody needs four `IF`s.

**Where is the maze in memory?** On the screen! The C64 keeps the colours in memory from address 52224 on: one byte for every block of 8 by 8 points, 40 in a line. Water is white on blue, and that is the number 22. So `PEEK()` can see if there is water somewhere, and it is four times as quick as taking a character out of a text.

```text
. . #      A crossing is 2 blocks wide and high. Its address is that of the block at the top left.
. . #      + 2     the block to the right of it: water, or an island (#)?
# # #      + 3     the next crossing to the right
           + 80    two lines down: water or an island?     + 120   the next crossing down
```

---

## 2 A boat

This is the main program. Save it as `oneboat.prg` in the same folder, and start it with `python3 compiler/ketch.py oneboat.prg -r` (with the name of your folder in front). Sail with the arrow keys, W, A, S and D, or joystick 2.

```ketch
* One boat that sails from crossing to crossing. RUN/STOP ends it
LOCAL x := 8, y := 16, p := 52305, d, wish := 0, t, j, u
DO SmallSea
SHAPE(1)
SHAPE(1, 1, "       ##")
SHAPE(1, 2, "    ########")
SHAPE(1, 3, "   ##########")
SHAPE(1, 4, "  ############")
SHAPE(1, 5, "       ##")
SHAPE(1, 6, "################")
SHAPE(1, 7, " ##############")
SHAPE(1, 8, "   ##########")
SPRITE(1, x, y, 1)
DO WHILE PEEK(203) <> 63
   d = 0                                        && at a crossing: is the way free?
   IF wish > 0
      IF PEEK(p + _look[wish]) = 22
         d = wish
         p = p + _go[d]
      ENDIF
   ENDIF
   FOR t = 1 TO 8                               && 8 turns to the next one
      u = SECONDS() + 0.04
      IF d > 0
         x = x + _mx[d]
         y = y + _my[d]
      ENDIF
      SPRITE(1, x, y)
      j = JOY(2, "X") + JOY(0, "X")
      IF j <> 0
         wish = 3 + j
      ENDIF
      j = JOY(2, "Y") + JOY(0, "Y")
      IF j <> 0
         wish = 2 + j
      ENDIF
      DO WHILE SECONDS() < u
      ENDDO
   NEXT
ENDDO
SPRITE(0)
CLEAR TYPEAHEAD
```

**The boat goes from crossing to crossing.** `p` is the address of the crossing that it goes to. Only at a crossing does it have to think: is there water? Then it sails 8 turns of 3 points, and is at the next one. So the boat can never be half on an island, and nobody has to look for that.

**`wish`** is what the player wants. It is remembered until the next crossing, so you can press a little early.

**`u`** makes each turn last 0.04 seconds. Without it the boat would go as fast as the C64 can, and slower when there is more to do.

---

## 3 A pirate

Where should a pirate go? To the boat, by the longest of the two ways: across or down. If there is an island, it takes the other one. And it never turns back: else it could go to and fro for ever.

```ketch
* file: toward.prg
* Where does a pirate at crossing p go, if the boat is a points to the right and b down? from: the way back, which it never takes
FUNCTION Toward(p, a, b, from)
LOCAL h := IIF(a > 0, 4, 2), v := IIF(b > 0, 3, 1), k, d
IF ABS(b) > ABS(a)                              && the longest way first
   k = h
   h = v
   v = k
ENDIF
FOR k = 1 TO 4
   d = IIF(k = 1, h, IIF(k = 2, v, IIF(k = 3, v, h)))
   IF k > 2
      d = IIF(d > 2, d - 2, d + 2)              && the opposite direction
   ENDIF
   IF d <> from
      IF PEEK(p + _look[d]) = 22
         RETURN d
      ENDIF
   ENDIF
NEXT
RETURN from
```

This works because the maze has **no dead ends**: every crossing has two ways out at least. So there is always one that isn't the way back.

Now the program with both. It is the same as `oneboat.prg`, with a few lines more. Save it as `twoboats.prg`.

```ketch
* The boat, and one pirate that hunts it. RUN/STOP ends it
LOCAL x := 8, y := 16, p := 52305, d, wish := 0, t, j, u
LOCAL px := 104, py := 64, q := 52557, e := 1, caught := .F.
DO SmallSea
SHAPE(1)
SHAPE(1, 1, "       ##")
SHAPE(1, 2, "    ########")
SHAPE(1, 3, "   ##########")
SHAPE(1, 4, "  ############")
SHAPE(1, 5, "       ##")
SHAPE(1, 6, "################")
SHAPE(1, 7, " ##############")
SHAPE(1, 8, "   ##########")
SPRITE(1, x, y, 1)
SPRITE(2, px, py, 10)                           && the same picture, in red
DO WHILE PEEK(203) <> 63 .AND. .NOT. caught
   d = 0                                        && at a crossing: is the way free?
   IF wish > 0
      IF PEEK(p + _look[wish]) = 22
         d = wish
         p = p + _go[d]
      ENDIF
   ENDIF
   e = Toward(q, x - px, y - py, IIF(e > 2, e - 2, e + 2))
   q = q + _go[e]
   FOR t = 1 TO 8
      u = SECONDS() + 0.04
      IF d > 0
         x = x + _mx[d]
         y = y + _my[d]
      ENDIF
      SPRITE(1, x, y)
      px = px + _mx[e]
      py = py + _my[e]
      SPRITE(2, px, py)
      IF ABS(x - px) + ABS(y - py) < 10
         caught = .T.
         EXIT
      ENDIF
      j = JOY(2, "X") + JOY(0, "X")
      IF j <> 0
         wish = 3 + j
      ENDIF
      j = JOY(2, "Y") + JOY(0, "Y")
      IF j <> 0
         wish = 2 + j
      ENDIF
      DO WHILE SECONDS() < u
      ENDDO
   NEXT
ENDDO
IF caught
   SOUND(110, 20, "S")
   @ 14, 0 SAY "Caught!"
ENDIF
INKEY(2)
SPRITE(0)
CLEAR TYPEAHEAD
```

`SPRITE(1, x, y)` is there in every turn, also when the boat stands still. That has a reason: `Toward()` is in a file of its own, and the C64 loads it at the first call. While the drive works Ketch switches the sprites off, so they must be shown again.

Is the pirate too good? It is as fast as you are, so it can't catch you from behind. But don't stop.

That is a game already, in one page. Try to add a crate before you read on.

---

## 4 From small to real

The real one is in `samples/cargo`. Its files, in the best order to read them:

| File | What it does |
|---|---|
| `coveshapes.prg` | the two pictures |
| `covetitle.prg` | the title, with a small film |
| `covemaze.prg` | the sea: islands, crates and bombs |
| `cargo.prg` | the game itself. The function `Voyage()` is one boat, from start to end |
| `covenew.prg` | another sea, made by chance |
| `coveend.prg` | "game over" |

You will know much of it from the small version: the arrays `_look`, `_go`, `_mx` and `_my`, the 8 turns of 3 points, and a pirate that goes the longest way first. What is new has one reason: **so many pirates take more time than there is.**

**Everything for the game is in one file.** Loading takes time, and the sprites are gone meanwhile, as you saw in step 3. So `Voyage()` only calls what is in `cargo.prg`.

---

## 5 The time of a turn

The screen is drawn 50 times a second. A turn takes two of these pictures: 40 thousandths of a second (ms). What takes longer comes a picture late, and you see that as a small jerk.

The first try of this game, with four pirates, took 68 ms: 15 turns in a second. This is about what a turn takes now, with up to five:

| | ms |
|---|---|
| all boats move | 4 |
| a pirate thinks | 7 to 17 |
| the helmsman | 1, or 5 if he turns |
| the boat | 2, or 8 at a crossing |
| cargo, and who touches whom | 2 to 10 |
| the C64 draws its screen and sprites meanwhile | some 3 |

These things made the difference:

1. **One call for all sprites.** [MOVESPRITE()](REFERENCE.md#movespritex-y-dx-dy--first) adds the steps to the places, and shows the sprites there:

```part cargo.prg
MOVESPRITE(x, y, dx, dy)                  && all six in one call
```

   For six sprites that takes 4 ms. With arrays and `SPRITE()` it would be more than 40.
2. **Not everybody thinks at the same time.** See the next step.
3. **`PEEK()`** in place of `SUBSTR()`, as in step 1. It is four times as quick.
4. **A variable where it matters.** An element of an array takes three times as long as a variable. For the pirates that is all right: only one of them thinks. But the direction of the boat is used in every turn, so it is in `bd`, and not in an array.
5. **No calls in the busiest place.** Calling a procedure with five values takes 3 ms. So the thinking stands in the loop itself.
6. **Whole numbers.** `x / 8` gives a number with decimals, and all calculating with it is slow. Put `INT()` around it.

**Measure, don't guess.** `bench/cove.prg` was written before the game, only to see if this could work. It counts its turns, and tells how many there were in a second. (It is from before `MOVESPRITE()`, and has four pirates without arrays.)

**Waiting for the screen.** The small version waits with `SECONDS()`. That is easy, but the clock doesn't know when a picture begins. For a simple game [WAITSCREEN()](REFERENCE.md#waitscreen) is best: one line, and everything moves smoothly. `samples/bounce.prg` shows it. Cargo Cove has a loop of its own:

```part cargo.prg
DO WHILE PEEK(_wait) < _line
ENDDO
```

`_wait` is the address 53265, and `_line` is 128: from line 256 on, the number there is 128 or more. It does the same as `WAITSCREEN()`, but who comes 2 ms late needn't wait for a whole picture more. For a game that uses nearly all the time there is, that makes the difference between 9% and 5% of late turns.

---

## 6 Many pirates

A pirate only has to think once in 8 turns, at a crossing. There are four, so each gets two turns: in the first it decides where it would like to go, in the second where it can go.

| Turn | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| Pirate | 1 likes | 1 goes | 2 likes | 2 goes | 3 likes | 3 goes | 4 likes | 4 goes |
| from level 3 on | | | | | | 5 likes | 5 goes | |

So every turn takes about as long, and the pirates are never at a crossing at the same time. You don't see that. You would see it if one turn in eight took twice as long.

**The fifth has no turns of its own.** It uses what is left of turn 6, and the turn of the fourth pirate, which then just takes the directions that lie there. So the orange one has no plan any more from level 3 on. A trick to save time became a part of the game.

**A turn can also be too short.** If the work is done within one picture, the next step comes too soon. In the few turns where that can happen the game waits for one picture more.

**They all follow one rule**, the one of step 3. Only the place that they want to go to is different:

| Pirate | Goes to |
|---|---|
| 1 purple | the boat |
| 2 cyan | a place in front of it: two crossings further in the direction that it sails |
| 3 green | a place behind it, just as far |
| 4 orange | anywhere; in level 2 mostly to the boat |
| 5 yellow | the boat, and it never rests |

That is enough to make them come from different sides. This is all that the second one needs for it (in the arrays the boat is 1, so the second pirate is 3):

```part cargo.prg
DO Order WITH x[1] + _aheadx[bd] - x[3], y[1] + _aheady[bd] - y[3]
```

`Order` puts the two directions in `_h` and `_v`, the best one first. If the first four don't hunt, each goes to its own corner. They do that every now and then: it gives the player some rest, and makes the hunt more exciting.

---

## 7 Steering that feels good

The first version had a lag, and you could feel it. There were two reasons, and each has a remedy.

**Fingers let go late.** Who sails to the right and wants to go down, presses "down" while "right" is still pressed. The game looked for left and right first, and didn't see "down". Now the **new** key counts:

```part cargo.prg
* Two directions at once: the new one counts, because fingers let go of the old key a little later
IF i <> oldx
   wish = IIF(i <> 0, 3 + i, IIF(k <> 0, 2 + k, wish))
   oldx = i
ENDIF
IF k <> oldy
   wish = IIF(k <> 0, 2 + k, IIF(i <> 0, 3 + i, wish))
   oldy = k
ENDIF
```

**And they press late.** The boat has just passed the crossing. A game that says "too late" is right, but it isn't nice. So for two turns the boat steps back to the crossing, and turns:

```part cargo.prg
ELSEIF left > 5                        && 3 or 6 points too late: go back to the crossing, if the way is free there
   k = a[1] - _go[bd]
   IF PEEK(k + _look[wish]) = 22
      i = wish
      x[1] = x[1] - dx[1] * (8 - left)
      y[1] = y[1] - dy[1] * (8 - left)
      left = 8
   ENDIF
```

You hardly see those few points, but you feel the difference. (Pressing too early was all right from the start: `wish` is remembered.)

---

## 8 Cargo

`covemaze.prg` draws the crates and bombs with `LINE()` and `PLOT()`. **Are they drawn again in every turn? No: only once**, when the level begins. You see them appear one by one.

- **They stay**, because the screen of Ketch is a picture in memory. What `LINE()` draws in it stays there, and the video chip shows it 50 times a second without any work for the program.
- **The boats don't wipe them out**, because those are sprites. The chip lays them over the picture while it draws the screen, and changes nothing under them. To move one, it only needs two new numbers.

A crate is six lines, and takes some 30 ms. All 82 take 2.5 seconds, and a turn has only 0.04. So this is a rule for every game: **draw once what stands still, and use sprites for what moves.**

There is no list with 82 crates. **The colour of a crossing tells what lies there.** It is the first colour times 16, plus the second:

| Number | Colours | What it is |
|---|---|---|
| 22 | white on blue | only water |
| 118 | yellow on blue | a crate |
| 166 | light red on blue | a bomb |
| 102 | blue on blue | something that has been taken |

To take a crate away, the game doesn't clear it. It makes it blue on blue: the lines are still there, but nobody sees them. That is four `POKE()`s, much quicker than drawing. With the sound and the points it is too much for one turn, so the work is spread over three. `job` remembers how far it is.

The score on the screen is written once in 8 turns at most, because a `SAY` of a number takes 6 ms.

---

## 9 Who touches whom

The C64 notes by itself which sprites have touched. `PEEK(53278)` gives a number, in which each sprite has its own value: 1, 2, 4, 8, 16 ... The boat is 1. So an odd number means: something has touched the boat. This is how to see who it was, the biggest first:

```ketch
k = 21
? "Touching:"
IF k > 15
   k = k - 16
   ? "pirate 4"
ENDIF
IF k > 7
   k = k - 8
   ? "pirate 3"
ENDIF
IF k > 3
   k = k - 4
   ? "pirate 2"
ENDIF
IF k > 1
   k = k - 2
   ? "pirate 1"
ENDIF
IF k = 1
   ? "the boat"
ENDIF
```
```output
Touching:
pirate 4
pirate 2
the boat
```

**But touching isn't fair.** One point is enough for the C64, and two boats that pass at a corner do touch. The player says: "it didn't even hit me!" So the game also measures the distance. Across and down together it must be less than 10 points; the boats are 16 wide:

```part cargo.prg
IF ABS(x[1] - x[3]) + ABS(y[1] - y[3]) < IIF(c[3] = _colour[3], 10, 22)
   i = 3
ENDIF
```

For a pirate that is afraid it is 22: there touching is enough. Be strict when it helps the player, and mild when it doesn't.

---

## 10 A sea by chance

A maze by chance must keep two promises: every crossing can be reached, and there is no dead end. Most programs for mazes have to remember where they have been. This one doesn't.

**Begin with only water**, and a rock at every corner between the crossings. Then most rocks get one piece of land, **to the right or down**. Follow such a piece to the next rock, and on: you always go right or down, so you end at the edge and never where you began. Land that makes no ring shuts nothing in, so all water hangs together.

```part covenew.prg
FOR r = 3 TO 13 STEP 2
   FOR c = 3 TO 25 STEP 2
      IF SUBSTR(m[r], c + 1, 1) = "." .AND. SUBSTR(m[r + 1], c, 1) = "." .AND. RANDOM(4) > 1
         IF RANDOM(2) = 1
            DO PutIn WITH m, r, c + 1, "#"
         ELSE
            DO PutIn WITH m, r + 1, c, "#"
         ENDIF
      ENDIF
   NEXT
NEXT
```

Then the program looks at every crossing. Has it only one way out? Then it digs another one. That can't shut anything in either.

It takes the C64 some 4 seconds. We let it make 150 seas, and a small program on the PC looked at each: all were good.

---

## 11 Change it yourself

Make a copy of the folder `samples/cargo` first. Easy things to begin with:

| You want | Where |
|---|---|
| another sea | `MazeText()` in `covemaze.prg`. Give every crossing two ways out |
| other boats | `coveshapes.prg` |
| more boats | `_boats = 3` in `cargo.prg` |
| a longer time for the bombs | `power = MAX(23 - _level * 3, 8)` in `Voyage()`: rounds of a third of a second |
| milder or stricter collisions | the 10 in the five lines with `ABS()` |
| other sounds | `SOUND()`: how high, how long, which kind, which voice |

And harder ones:

1. A boat with treasure that comes now and then, for extra points.
2. A tunnel: who leaves the sea at the left comes back at the right.
3. The best scores in a table on the disk. `samples/trader/best.prg` shows how.
4. A sixth pirate. Look at the time that you have left before you begin! The C64 has 8 sprites, so that isn't the limit.

**What doesn't fit:** there are only two pictures for sprites, so the boat can't look to the left or to the right. And nobody can go faster than 3 points in a turn, unless a crossing still is a whole number of turns away: 6 turns of 4 points is possible, but then the pirates have only 6 turns to think in.

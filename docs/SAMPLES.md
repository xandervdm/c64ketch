# The samples

Every sample is a program to use or to play, and a lesson: the source has comments, and most files begin with *It shows:*. This document tells what there is, how to start it, and what you can learn from it.

**The games:** [Cargo Cove](#cargo-cove) · [Seven Harbours](#seven-harbours) · [Falling Letters](#falling-letters) · [Two small games](#two-small-games)

**The programs for work:** [Customers and orders](#customers-and-orders) · [The shop](#the-shop) · [DBU](#dbu) · [Look, orders, menu, big](#smaller-ones)

**To learn from:** [The first program](#the-first-program) · [The tutorial](#the-tutorial) · [Speed tests](#speed-tests) · [Which sample shows what?](#which-sample-shows-what)

## Starting one

In the folder of Ketch:

    ./build.sh run cargo

This builds everything and starts Cargo Cove in VICE. For another one, use the name in the table.
Without Oscar64, use the disks of the zip: drop one on VICE, or type `LOAD "NAME",8` and `RUN`.

| Name | Disk | What it is |
|---|---|---|
| `cargo` | `cargo.d64` | Cargo Cove: a maze chase game with a boat, and four or five pirates |
| `trader` | `trader.d64` | Seven Harbours: buy, sail and sell |
| `letters` | `letters.d64` | Falling Letters: shoot the letters of a word, alone or with two |
| `guess` | `games.d64` | guess the number |
| `catch` | `games.d64` | catch what falls |
| `bounce` | `games.d64` | five balls that bounce |
| `customer` | `ketch.d64` | customers, orders, invoices and payments |
| `shop` | `shop.d64` | a complete program for a small business |
| `dbu` | `dbu.d64` | look at any table, change it, make a new one |
| `look` | `orders.d64` | the same in one file of source |
| `orders` | `orders.d64` | a list from two tables |
| `menu` | `menu.d64` | a menu that starts other programs |
| `big` | `big.d64` | a table of 1,500 records |
| `hello` | `games.d64` | the first program |
| `bench`, `cove` | `ketch.d64`, `cove.d64` | speed tests |

**Joystick or keys?** `build.sh` starts VICE without a joystick, so that the space bar stays a key. Switch joystick 2 on in the settings of VICE if you have one. The three big games and `catch` can be played with the keys too.

# The games

## Cargo Cove

Sail between the islands and collect all the cargo. Four pirates want your boat, and from level 3 on five. (`samples/cargo`)

| Key | |
|---|---|
| space bar | start, and play with the arrow keys or W, A, S and D |
| button of joystick 2 | start, and play with the joystick |
| M | the same sea in every level, or a new one each time |
| RUN/STOP | end this game |
| Q | leave, on the title screen |

The boat sails on by itself until it meets an island. It turns at the crossings: press a little early, and it turns at the next one. Turning back can be done anywhere.

| | Points |
|---|---|
| a crate | 10 |
| a bomb | 50 |
| the first, second, third, fourth and fifth pirate that you sink with one bomb | 200, 400, 800, 1,600, 3,200 |

**A bomb** makes the pirates blue and afraid. They sail anywhere, and sink when you touch them. When they blink it is nearly over. A pirate that has sunk is back in its corner at once, and is not afraid any more.

**The pirates** stay near their own corners at first. Then they hunt for a while, and go back again.

| Pirate | When it hunts |
|---|---|
| purple | comes straight to you |
| cyan | wants to be in front of you |
| green | wants to be behind you |
| orange | sails anywhere; in level 2 it mostly hunts too |
| yellow | there from level 3 on: comes straight to you, and never goes back to its corner |

**You have three boats.** If a pirate catches one, the cargo that you have stays collected. A pirate has you when the two boats are nearly half over each other: if only the corners touch, you get away.

**In a higher level** the pirates hunt longer and rest shorter, and the bombs work for a shorter time: 6 seconds in level 1, less than 3 from level 5 on. Nobody sails faster.

**Tips**
- Keep moving. The boat is as fast as the pirates, so one behind you can't catch you.
- Wait with a bomb until all four are near. One bomb with four pirates gives 3,000 points, with five 6,200; all the crates of a sea give some 800.
- The pirates go for the nearest way across or down, and don't think about the islands. Put an island between you.

**To learn from:** how six sprites move at a steady speed, how to use the colours of the screen as a map, and how to make a maze by chance. [CARGO.md](CARGO.md) builds the game up step by step.

## Seven Harbours

You have a small ship, a debt, and 180 days. Buy where it is cheap, sail, and sell where it is dear. (`samples/trader`)

- Each harbour has goods that are cheap there, and goods that it pays well for. The pattern stays, so remember it.
- At sea there are storms and pirates. Have the ship repaired in time; guns help.
- Only Port Ashby and Kingsmouth have a bank. A debt grows by 3% every ten days.
- **K** keeps the voyage on the disk, so you can go on another day. The best captains stay on the disk too.

(H) on the first screen tells the rest.

**To learn from:** a game that waits for the player, in small files that are loaded when they are needed; a map drawn from numbers in a text; saving a game in a table.

## Falling Letters

Letters fall from the sky. Shoot those of the word before the other player has them all. For one player against the computer, or two. (`samples/letters`)

- Player 1 has the keys A, D and the space bar, or joystick 2. Player 2 has joystick 1.
- A is 1 point and Z is 26. Who has the word first gets 100 more. After five rounds the points decide.
- At level 2 it is faster, and you can shoot letters that the other one has: he loses them.
- **W** opens the table of words in DBU: put in your own.

Its idea comes from "Alphabet Cadet" by John Ryan (RUN magazine, July 1988); the program, the words and the pictures are new.

**To learn from:** `GLIDE()`, which moves all letters at once; a computer that plays, with rests to make it human; a game that takes its words from a table.

## Two small games

- **`guess.prg`**: guess the number. It shows a loop in a loop, a form with one field, and F1 for a hint with `SET KEY`.
- **`catch.prg`**: catch what falls. In one page of source: sprites, joystick, sound and `HIT()`. The best one to begin with if you want to make a game. The [reference](REFERENCE.md#a-small-game) has it too.

Not a game, but good to look at: **`bounce.prg`**, five balls that bounce over the screen. It shows `MOVESPRITE()`, which moves many sprites in one call, and `WAITSCREEN()`, which makes it smooth.

# The programs for work

## Customers and orders

`customer.prg` with fourteen more files: a small but complete program, as they were made with Clipper in 1988. New customers, orders with tax, invoices on paper, payments, who is late, totals, and a chart of the months.

| File | It shows |
|---|---|
| `customer.prg` | a menu, and what must stay in memory |
| `newone.prg`, `change.prg` | a form that checks what is typed |
| `find.prg` | a record on the screen, with keys to do something with it |
| `browse.prg` | a list, and `SET FILTER` |
| `neworder.prg`, `payment.prg` | changing two tables at the same time |
| `showorders.prg`, `stillopen.prg` | `LOCATE` and `CONTINUE`; a total with `SUM` |
| `overdue.prg`, `printdue.prg` | calculating with dates; the same list on paper |
| `invoice.prg`, `printto.prg` | a printed page, or one in a file |
| `total.prg`, `months.prg` | totals in one go; a chart from an array |
| `house.prg` | `PACK` and `REINDEX` |

## The shop

For a small business that wants to work with it: customers, articles and stock, quotes and invoices, payments, who owes money, what to order, and the tax for each month. (`samples/shop`)

It begins with an example, so you can try everything. *(E)xample, or empty* makes it empty for your own work, and *(S)ettings* has your name and the tax. What you enter stays on `shop.d64`, also when you build again.

*(F)iles for the PC* writes text files that a spreadsheet can open, with a line for each record and commas between the fields:

| File | Fields |
|---|---|
| `ARTICLES.CSV` | code, description, unit, price, cost, stock, minimum, supplier, taxed (T or F) |
| `CUSTOMERS.CSV` | number, name, contact, street, town, phone, days to pay, note, since, last invoice, owes |
| `INVOICES.CSV` | number, date, customer number, name, reference, without tax, tax, total, paid, to be paid before |
| `PAYMENTS.CSV` | number of the invoice, date, customer number, name, amount, how |

Dates look like 20261231. For invoices and payments the program asks from which day to which day. Close VICE and copy a file from the disk with `c1541 -attach build/shop.d64 -read invoices.csv invoices.csv`. When you open it, choose the comma, and code
page 437 for letters with an accent.

**To learn from:** a program that is bigger than the memory. Its six parts are programs of their own that start each other with `RUN`, and `common.prg` has what they all need. `writefile.prg` has `COPY TO ... DELIMITED`.

## DBU

Named after the tool that came with Clipper. Open any table, change it in a list, find, sort, count, print, make a new table or give one other fields. (`samples/dbu`)

**To learn from:** a program that doesn't know the names of the fields: `FIELD()`, `FCOUNT()` and macros, and a condition that the user types (`dbonly.prg`: (O)nly, (W)rite it yourself). And `DBEDIT()` with keys of your own.

## Smaller ones

- **`look.prg`**: look at any table, and change it, in one file of source. Read it before DBU.
- **`orders.prg`**: the orders with the name of the customer from another table.
- **`menu.prg`**: a menu that starts other programs; they come back to it.
- **`big.prg`**: a loop, an index and `SEEK` in a table that doesn't fit in memory, with the time that each takes.

# To learn from

## The first program

**`hello.prg`** is an invoice: variables, `?`, a procedure with values, `IF`, and decimals that are always right.

## The tutorial

`samples/tutorial` has the finished program of [TUTORIAL.md](TUTORIAL.md): the stock of a small shop. Begin there if Ketch is new to you.

## Speed tests

- **`bench/bench.prg`** and `bench/bench.bas` do the same work in Ketch and in BASIC.
- **`bench/cove.prg`** came before Cargo Cove: can Ketch move five sprites quickly enough? It tells how many turns it did in a second.

## Which sample shows what?

| You want | Look at |
|---|---|
| a form that checks what is typed | `newone.prg`, `shop/person.prg` |
| a list to choose from | `look.prg`, `shop/pickart.prg` |
| a list with keys of your own | `shop/goods.prg`, `dbu/dbbrowse.prg` |
| two tables together | `orders.prg`, `neworder.prg` |
| printing | `invoice.prg`, `shop/docprint.prg` |
| totals and a chart | `months.prg`, `shop/totals.prg` |
| making a table | `shop/makeall.prg` |
| a program in more parts | `menu.prg`, `shop/shop.prg` |
| sprites and a joystick | `catch.prg`, then `cargo/cargo.prg` |
| many sprites at once, and smooth movement | `bounce.prg` |
| big letters on a title screen | `cargo/covetitle.prg`, `letters/letintro.prg` |
| drawing | `cargo/covemaze.prg`, `trader/voyage.prg` |
| sound | `guess.prg`, `letters/letround.prg` |
| chance | `cargo/covenew.prg`, `trader/trouble.prg` |
| saving a game | `trader/keepit.prg`, `trader/restore.prg` |

# Trying Ketch on a real C64

Until now Ketch has only run in VICE and in a simulator. If you have a real C64 (or an Ultimate 64, or another one that isn't an emulator), this list shows what is worth a try. It takes about half an hour, and longer with a stock 1541, because of the loading. Every part of it helps: with little time, do only 1 to 4.

**First write down:** the C64 (PAL or NTSC, which model), the drive (1541, 1571, 1581, SD2IEC, Pi1541, Ultimate ...), a cartridge or another KERNAL, and the printer if there is one.

You need `ketch.d64`, `games.d64`, `letters.d64`, `trader.d64`, `cargo.d64`, `dbu.d64` and `shop.d64`: they are in the folder `disks` of the zip, or in `build` if you built Ketch yourself. Use copies: the programs write on them.

| | Do this | It should |
|---|---|---|
| 1 | `LOAD "CUSTOMER",8` and `RUN` | unpack for 4 seconds, then ask for the date. A stock 1541 takes one and a half minutes to load |
| 2 | Look at the letters | be readable, in 80 columns. Is it better on another screen or with another cable? |
| 3 | `F`, type `smi`, RETURN | show the customer Smith |
| 4 | `C`, change the city, SHIFT + RETURN, `L` | save it without an error |
| 5 | `B`, then `A` | show all customers, page after page with RETURN |
| 6 | `E`: enter an order, save it, and print the invoice to a file | have INVOICE.PRN on the disk afterwards |
| 7 | With a printer: `O`, `P`, `P` | print the overdue orders on one page |
| 8 | `L`, a key, and `RUN` | start again without loading |
| 9 | Switch off and on, start again, look for Smith | still have your change |
| 10 | `dbu.d64`: `LOAD "DBU",8`, open ORDERS, `I`, `M` | make an index: this takes a while |
| 11 | `games.d64`: `LOAD "CATCH",8`, joystick in port 2 | move the plate, make sounds, end after three misses |
| 12 | `letters.d64`: `LOAD "LETTERS",8`, two joysticks | move smoothly, without flicker or rubbish |
| 13 | `trader.d64`: `LOAD "TRADER",8` | show a ship that sails; with sound |
| 14 | `cargo.d64`: `LOAD "CARGO",8`, joystick in port 2 | move evenly; the boat goes down when a pirate touches it |
| 15 | `shop.d64`: `LOAD "SHOP",8`, `Y` for the example, the date, SHIFT + RETURN, then `F`, `A` | write ARTICLES.CSV on the disk |
| 16 | In 11 to 13: wait for something to load while there are sprites | hide them, load, and go on |
| 17 | On an NTSC C64: the games | work as well. The sounds are a little higher |

**If something goes wrong,** what helps most: what you did, what the screen shows (a photo is fine), and if it happens again. Write it in an issue on GitHub.

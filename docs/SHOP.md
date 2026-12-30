# The shop and your PC

The shop (`samples/shop`, on `shop.d64`) can exchange data with a spreadsheet: *(F)iles for the PC* in the main menu. The files are text, with a line for each record and commas between the fields. Every spreadsheet
can open and write them.

## From the shop to the PC

1. Choose *(F)iles for the PC* and then what you want. For invoices and payments the program asks from which day to which day.
2. Close VICE. It writes the disk only when it stops.
3. In the folder of Ketch: `./build.sh files shop`. The files are in `build/files/shop` now. (On Windows: `py tools/files.py shop`. In the zip of a release it takes `disks/shop.d64`.)
4. Open one with LibreOffice or Excel. If it asks: the comma stands between the fields, and the letters are UTF-8.

There is no line with headings. These are the columns:

| File | Columns |
|---|---|
| `ARTICLES.CSV` | code, description, unit, price, cost, stock, minimum, supplier, taxed (T or F) |
| `CUSTOMERS.CSV` | number, name, contact, street, town, phone, days to pay, note, since, last invoice, owes |
| `INVOICES.CSV` | number, date, customer number, name, reference, without tax, tax, total, paid, to be paid before |
| `PAYMENTS.CSV` | number of the invoice, date, customer number, name, amount, how |

Dates look like 20261231. Quotes are not in the invoices.

## From the PC to the shop

Articles and prices of a supplier, or customers, can go in. The columns must stand in this order; those at the end can be left out, and a cell can be empty:

- **Articles:** code, description, unit, price, cost, stock, minimum, supplier, taxed.
- **Customers:** number, name, contact, street, town, phone, days to pay, note. The number is not used, but its column must be there.

So the files that the shop writes can be changed on the PC and go in again.

1. Save the sheet as CSV. Commas, semicolons or tabs between the fields are all right.
2. Close VICE, and put it on the disk: `./build.sh files shop prices.csv`. A long name is cut; it tells how the file is called on the disk.
3. In the shop: *(F)iles for the PC*, *(N)ew articles, prices* or *(M)ore customers*, and the name of the file.
4. It shows how many are new, how many are there already, and the first eight. Nothing in the shop has changed yet. *Y* puts them in, *N* leaves all as it was.

What happens with a line:

- **The code is there already:** the article gets what is in the file: description, unit, price, cost, minimum, supplier, taxed. Its stock stays as it is. What is empty in the file changes nothing.
- **A new code:** a new article, with the stock of the file. It is taxed, unless there is an F or N.
- **The name of the customer is there already:** the contact, address and so on change. **A new name:** a new customer with the next number.
- **Left out:** a line without a code or name, and a line with letters in the price, such as headings. If a code or name is there more than once, only the last one counts.
- **Amounts** can be 1250.5, 1,250.50, 1.250,50, 12,50 or $12.50. Below zero, or too big for the field, it becomes 0.

## How much fits

A 1541 disk is small, and while a file goes in, its lines are on the disk twice. On a new shop disk, with the example, there is room for about 100 articles or 70 customers at a time. When you begin with your own work, *(E)xample, or empty* asks if
you still need the example. Without it about 170 articles or 110 customers fit. What you have entered already takes room too. The program reads at most 500 lines.

When the disk gets full it says so. What is in the shop by then is all right; after making room the same file can be read again. (An article or customer with the name "?" was only half done: delete it.)

It takes long on a stock 1541, because the drive reads and writes 400 characters a second: 20 articles took eight minutes in the simulator of the tests. In VICE, use Warp. A drive with fast loading needs much less.

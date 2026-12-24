* The first Ketch program: an invoice
PRIVATE total
total = 0
? "INVOICE"
? REPLICATE("-", 36)
DO Item WITH "Sail cloth, 12 m", 12, 24.95
DO Item WITH "Rope, 50 m", 2, 39.50
DO Item WITH "Anchor", 1, 189.00
? REPLICATE("-", 36)
DO Line WITH "Total", total
DO Line WITH "GST 15%", total * 0.15
DO Line WITH "To pay", total * 1.15
?
IF total > 500
   ? "Thank you! Delivery is free."
ELSE
   ? "Thank you!"
ENDIF
RETURN

PROCEDURE Item
PARAMETERS name, count, price
total = total + count * price     && total belongs to the main program
DO Line WITH name, count * price
RETURN

PROCEDURE Line
PARAMETERS name, amount
? name + SPACE(24 - LEN(name)), STR(amount, 10, 2)
RETURN

* What this customer still has to pay for orders
FUNCTION StillOpen()
* A function gives back one value: here a total that SUM calculates over the records for which the condition is true
LOCAL sum
SELECT orders
SUM amount TO sum FOR name == customer->lastname .AND. .NOT. paid
SELECT customer
RETURN sum

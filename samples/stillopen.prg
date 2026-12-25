* What this customer still has to pay for orders
FUNCTION StillOpen()
LOCAL sum
SELECT orders
SUM amount TO sum FOR name == customer->lastname .AND. .NOT. paid
SELECT customer
RETURN sum

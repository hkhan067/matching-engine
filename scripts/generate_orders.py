import csv
import random

from pathlib import Path

def generate_orders():
    output_path = Path("data/orders.csv")
    output_path.parent.mkdir(exist_ok=True)
    
    with open(output_path, 'w', newline="") as file:
        writer = csv.writer(file)
        
        writer.writerow(["id", "side", "price", "quantity"])
        
        for orderID in range(1, 1000):
            side = random.choice(["Buy", "Sell"])
            price = round(random.uniform(90.00, 110.500), 2)
            quantity = random.randint(1, 100)
            writer.writerow([orderID, side, price, quantity])
    
    print(f"Generated Orders in {output_path}")

if __name__ == "__main__":
    generate_orders()
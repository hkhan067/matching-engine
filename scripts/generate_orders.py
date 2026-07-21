import argparse
import csv
import random
from pathlib import Path


def positive_int(value: str) -> int:
    parsed_value = int(value)
    if parsed_value <= 0:
        raise argparse.ArgumentTypeError("value must be greater than zero")
    return parsed_value


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Generate deterministic synthetic limit-order CSV data."
    )
    parser.add_argument("--orders", type=positive_int, default=1_000_000)
    parser.add_argument("--min-price", type=positive_int, default=1)
    parser.add_argument("--max-price", type=positive_int, default=1_000)
    parser.add_argument("--min-quantity", type=positive_int, default=1)
    parser.add_argument("--max-quantity", type=positive_int, default=100)
    parser.add_argument("--seed", type=int, default=42)
    parser.add_argument("--output", type=Path, default=Path("data/orders.csv"))
    return parser.parse_args()


def generate_orders(
    output_path: Path,
    order_count: int,
    min_price: int,
    max_price: int,
    min_quantity: int,
    max_quantity: int,
    seed: int,
) -> None:
    if min_price > max_price:
        raise ValueError("min price cannot exceed max price")
    if min_quantity > max_quantity:
        raise ValueError("min quantity cannot exceed max quantity")

    output_path.parent.mkdir(parents=True, exist_ok=True)
    random_generator = random.Random(seed)

    with output_path.open("w", newline="") as file:
        writer = csv.writer(file)
        writer.writerow(["id", "side", "price", "quantity"])

        for order_id in range(1, order_count + 1):
            side = random_generator.choice(["Buy", "Sell"])
            price = random_generator.randint(min_price, max_price)
            quantity = random_generator.randint(min_quantity, max_quantity)
            writer.writerow([order_id, side, price, quantity])

    print(
        f"Generated {order_count:,} orders in {output_path} "
        f"(seed={seed}, price={min_price}-{max_price}, "
        f"quantity={min_quantity}-{max_quantity})"
    )


if __name__ == "__main__":
    arguments = parse_args()
    generate_orders(
        output_path=arguments.output,
        order_count=arguments.orders,
        min_price=arguments.min_price,
        max_price=arguments.max_price,
        min_quantity=arguments.min_quantity,
        max_quantity=arguments.max_quantity,
        seed=arguments.seed,
    )

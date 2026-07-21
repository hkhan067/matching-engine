import argparse
import hashlib
import re
import statistics
import subprocess
import tempfile
from pathlib import Path


def non_negative_int(value: str) -> int:
    parsed_value = int(value)
    if parsed_value < 0:
        raise argparse.ArgumentTypeError("value cannot be negative")
    return parsed_value


def positive_int(value: str) -> int:
    parsed_value = int(value)
    if parsed_value <= 0:
        raise argparse.ArgumentTypeError("value must be greater than zero")
    return parsed_value


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Run repeatable matching-phase benchmarks."
    )
    parser.add_argument(
        "--binary",
        type=Path,
        default=Path("build-release/matching_engine"),
    )
    parser.add_argument(
        "--orders",
        type=Path,
        default=Path("data/orders.csv"),
    )
    parser.add_argument("--runs", type=positive_int, default=30)
    parser.add_argument("--warmups", type=non_negative_int, default=3)
    return parser.parse_args()


def extract_value(report: str, label: str) -> str:
    match = re.search(rf"^{re.escape(label)}:\s*(.+)$", report, re.MULTILINE)
    if match is None:
        raise RuntimeError(f"benchmark report is missing '{label}'")
    return match.group(1).strip()


def sha256_file(file_path: Path) -> str:
    digest = hashlib.sha256()
    with file_path.open("rb") as file:
        for chunk in iter(lambda: file.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def run_once(
    binary_path: Path,
    orders_path: Path,
    report_path: Path,
) -> tuple[int, int, float]:
    subprocess.run(
        [str(binary_path), str(orders_path), str(report_path)],
        input="3\n",
        text=True,
        capture_output=True,
        check=True,
    )

    report = report_path.read_text()
    orders_loaded = int(extract_value(report, "Preloaded orders").replace(",", ""))
    trade_executions = int(
        extract_value(report, "Trade executions").replace(",", "")
    )
    matching_time = float(extract_value(report, "Matching time").removesuffix(" ms"))
    return orders_loaded, trade_executions, matching_time


def main() -> None:
    arguments = parse_args()
    binary_path = arguments.binary.resolve()
    orders_path = arguments.orders.resolve()

    if not binary_path.is_file():
        raise FileNotFoundError(f"matching-engine binary not found: {binary_path}")
    if not orders_path.is_file():
        raise FileNotFoundError(f"orders CSV not found: {orders_path}")

    measured_results: list[tuple[int, int, float]] = []

    with tempfile.TemporaryDirectory(prefix="matching-engine-benchmark-") as temp_dir:
        report_path = Path(temp_dir) / "stats.txt"

        for _ in range(arguments.warmups):
            run_once(binary_path, orders_path, report_path)

        for _ in range(arguments.runs):
            measured_results.append(run_once(binary_path, orders_path, report_path))

    order_counts = {result[0] for result in measured_results}
    trade_counts = {result[1] for result in measured_results}
    if len(order_counts) != 1 or len(trade_counts) != 1:
        raise RuntimeError("order or trade counts changed between benchmark runs")

    matching_times = [result[2] for result in measured_results]
    median_time = statistics.median(matching_times)

    print("MATCHING ENGINE BENCHMARK")
    print(f"Orders SHA-256: {sha256_file(orders_path)}")
    print(f"Preloaded orders: {measured_results[0][0]:,}")
    print(f"Trade executions: {measured_results[0][1]:,}")
    print(f"Warmup runs: {arguments.warmups}")
    print(f"Measured runs: {arguments.runs}")
    print(f"Median matching time: {median_time:.3f} ms")
    print(f"Minimum matching time: {min(matching_times):.3f} ms")
    print(f"Maximum matching time: {max(matching_times):.3f} ms")
    raw_times = ", ".join(f"{time:.3f}" for time in matching_times)
    print(f"Raw matching times: {raw_times}")


if __name__ == "__main__":
    main()

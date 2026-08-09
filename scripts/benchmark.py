import math
import subprocess
from pathlib import Path


ROOT_PATH = Path(__file__).resolve().parent.parent
BINARY_PATH = ROOT_PATH / "build-release/matching_engine"
ORDERS_PATH = ROOT_PATH / "data/orders.csv"
REPORT_PATH = ROOT_PATH / "data/benchmark_stats.txt"
WARMUP_RUNS = 5
MEASURED_RUNS = 100


def run_once() -> float:
    subprocess.run(
        [str(BINARY_PATH), str(ORDERS_PATH), str(REPORT_PATH)],
        input="3\n",
        text=True,
        stdout=subprocess.DEVNULL,
        check=True,
    )

    for line in REPORT_PATH.read_text().splitlines():
        if line.startswith("Matching time:"):
            return float(line.split()[2])

    raise RuntimeError("matching time was not found in the benchmark report")


def percentile(values: list[float], percent: int) -> float:
    ordered_values = sorted(values)
    index = math.ceil(percent / 100 * len(ordered_values)) - 1
    return ordered_values[index]


def main() -> None:
    if not BINARY_PATH.is_file():
        raise SystemExit("Build the Release executable before running the benchmark.")
    if not ORDERS_PATH.is_file():
        raise SystemExit("Generate data/orders.csv before running the benchmark.")

    for _ in range(WARMUP_RUNS):
        run_once()

    matching_times = [run_once() for _ in range(MEASURED_RUNS)]

    print("MATCHING ENGINE BENCHMARK")
    print(f"Warmup runs: {WARMUP_RUNS}")
    print(f"Measured runs: {MEASURED_RUNS}")
    print(f"p50 matching time: {percentile(matching_times, 50):.3f} ms")
    print(f"p95 matching time: {percentile(matching_times, 95):.3f} ms")
    print(f"p99 matching time: {percentile(matching_times, 99):.3f} ms")


if __name__ == "__main__":
    main()

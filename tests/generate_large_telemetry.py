"""Generate deterministic, simulated telemetry for M5.1 correctness checks."""

import argparse
import csv
from datetime import datetime, timedelta
from pathlib import Path

HEADER = ("timestamp_utc", "vehicle_id", "speed_kmh", "latitude", "longitude")
START_UTC = datetime(2026, 12, 6, 8)
SAMPLES_PER_VEHICLE = 100


def coordinate(units):
    """Format an integer number of ten-thousandths of a degree."""
    sign = "-" if units < 0 else ""
    degrees, fraction = divmod(abs(units), 10_000)
    return f"{sign}{degrees}.{fraction:04d}"


def generate(destination, vehicles):
    # Exclusive creation protects previous datasets and arbitrary existing files.
    with destination.open("x", encoding="utf-8", newline="") as output:
        writer = csv.writer(output, lineterminator="\n")
        writer.writerow(HEADER)
        for tick in range(SAMPLES_PER_VEHICLE):
            timestamp = (START_UTC + timedelta(seconds=tick)).isoformat() + "Z"
            speed = 80 if tick % 2 == 0 else 140
            for vehicle in range(1, vehicles + 1):
                latitude = longitude = ""
                if tick % 4 < 2:
                    latitude = coordinate((97 * vehicle + 37 * tick) % 1_800_000 - 900_000)
                    longitude = coordinate((211 * vehicle + 53 * tick) % 3_600_000 - 1_800_000)
                writer.writerow((timestamp, f"V{vehicle:04d}", speed, latitude, longitude))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="New CSV path outside the repository")
    parser.add_argument("--vehicles", type=int, default=1000, help="Vehicle count, from 1 to 1000")
    args = parser.parse_args()
    if not 1 <= args.vehicles <= 1000:
        parser.error("--vehicles must be in [1, 1000]")
    try:
        generate(args.output, args.vehicles)
    except (OSError, ValueError) as error:
        parser.exit(1, f"Generation failed: {error}\n")
    print(f"Wrote {args.vehicles * SAMPLES_PER_VEHICLE} simulated records to {args.output}")


if __name__ == "__main__":
    main()

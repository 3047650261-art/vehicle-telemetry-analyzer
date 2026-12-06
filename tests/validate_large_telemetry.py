"""Validate the M5.1 dataset and optionally the complete default CLI report."""

import argparse
from collections import Counter, defaultdict
import csv
from datetime import datetime
import hashlib
from itertools import zip_longest
import json
import math
from pathlib import Path
import re

HEADER = ["timestamp_utc", "vehicle_id", "speed_kmh", "latitude", "longitude"]
FIELD = r'(?:[^",]*|"(?:[^"]|"")*")'
CSV_ROW = re.compile(rf"{FIELD}(?:,{FIELD}){{4}}")
TIMESTAMP = re.compile(r"[0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:[0-9]{2}Z")
VEHICLE = re.compile(r"[A-Za-z0-9_-]{1,32}")
DECIMAL = re.compile(r"-?[0-9]+(?:\.[0-9]+)?")
SPEED_PROFILE = {80: 50, 140: 50}
THRESHOLD = 120


def require(condition, message):
    if not condition:
        raise ValueError(message)


def parse_csv_row(raw, line):
    require(raw.endswith(b"\n") and b"\r" not in raw, f"CSV line {line}: expected LF")
    text = raw[:-1].decode("utf-8-sig" if line == 1 else "utf-8")
    require(CSV_ROW.fullmatch(text), f"CSV line {line}: expected five well-formed fields")
    return next(csv.reader([text], strict=True))


def number(text, low, high, field, line):
    require(DECIMAL.fullmatch(text), f"CSV line {line}: invalid {field} decimal")
    value = float(text)
    require(math.isfinite(value) and low <= value <= high, f"CSV line {line}: {field} out of range")
    if value == 0:
        require(not any(digit in "123456789" for digit in text), f"CSV line {line}: {field} underflow")
    return value


def read_dataset(path, expected_vehicles):
    digest = hashlib.sha256()
    vehicles = defaultdict(dict)
    exceedances = []
    byte_count = 0
    records = 0
    with Path(path).open("rb") as source:
        raw = source.readline()
        digest.update(raw)
        byte_count += len(raw)
        require(parse_csv_row(raw, 1) == HEADER, "CSV line 1: unexpected header")
        for line, raw in enumerate(source, start=2):
            digest.update(raw)
            byte_count += len(raw)
            timestamp, vehicle, speed_text, lat_text, lon_text = parse_csv_row(raw, line)
            require(TIMESTAMP.fullmatch(timestamp), f"CSV line {line}: invalid UTC timestamp syntax")
            try:
                datetime.fromisoformat(timestamp[:-1])
            except ValueError as error:
                raise ValueError(f"CSV line {line}: invalid UTC date or time") from error
            require(VEHICLE.fullmatch(vehicle), f"CSV line {line}: invalid vehicle ID")
            speed = number(speed_text, 0, 400, "speed", line)
            require(bool(lat_text) == bool(lon_text), f"CSV line {line}: incomplete GPS pair")
            gps = None
            if lat_text:
                gps = (number(lat_text, -90, 90, "latitude", line),
                       number(lon_text, -180, 180, "longitude", line))
            sample = (speed, gps)
            samples = vehicles[vehicle]
            if timestamp in samples:
                issue = "duplicate" if samples[timestamp] == sample else "conflict"
                raise ValueError(f"CSV line {line}: {issue} for {vehicle}, {timestamp}")
            samples[timestamp] = sample
            records += 1
            if speed > THRESHOLD:
                exceedances.append((line, vehicle, timestamp, speed, gps))

    require(len(vehicles) == expected_vehicles, f"CSV: expected {expected_vehicles} vehicles, got {len(vehicles)}")
    expected_ids = {f"V{vehicle:04d}" for vehicle in range(1, expected_vehicles + 1)}
    actual_ids = set(vehicles)
    missing_ids = sorted(expected_ids - actual_ids)
    unexpected_ids = sorted(actual_ids - expected_ids)
    if missing_ids or unexpected_ids:
        raise ValueError(
            "CSV: unexpected vehicle ID set; "
            f"missing={missing_ids[:5]} ({max(0, len(missing_ids) - 5)} omitted), "
            f"unexpected={unexpected_ids[:5]} ({max(0, len(unexpected_ids) - 5)} omitted)"
        )
    require(records == expected_vehicles * 100, f"CSV: expected {expected_vehicles * 100} records, got {records}")
    gps_by_speed = Counter()
    for vehicle, samples in vehicles.items():
        require(len(samples) == 100, f"CSV: {vehicle} must have 100 unique timestamps")
        require(Counter(speed for speed, _ in samples.values()) == SPEED_PROFILE,
                f"CSV: {vehicle} must have 50 records at each of 80 and 140 km/h")
        gps_speeds = [speed for speed, gps in samples.values() if gps is not None]
        require(len(gps_speeds) == 50, f"CSV: {vehicle} must have 50 complete GPS records")
        gps_by_speed.update(gps_speeds)

    manifest = {
        "csv_bytes": byte_count,
        "csv_sha256": digest.hexdigest(),
        "records": records,
        "vehicles": len(vehicles),
        "unique_keys": records,
        "invalid_records": 0,
        "duplicates": 0,
        "conflicts": 0,
        "blank_lines": 0,
        "gps_records": sum(gps_by_speed.values()),
        "gps_by_speed_kmh": dict(sorted(gps_by_speed.items())),
        "exceedances": len(exceedances),
    }
    return manifest, vehicles, exceedances


def expected_report(csv_path, report_path, manifest, vehicles, exceedances):
    yield from (
        "Analysis Configuration",
        f"Input: {csv_path}",
        f"Threshold: {THRESHOLD:.2f} km/h",
        "Sort: vehicle-id",
        f"Output: {report_path}",
        "",
        "Data Quality Summary",
        f"Total records: {manifest['records']}",
        f"Valid records: {manifest['records']}",
        f"Invalid records: {manifest['invalid_records']}",
        f"Duplicate records: {manifest['duplicates']}",
        f"Conflicting records: {manifest['conflicts']}",
        f"Blank lines: {manifest['blank_lines']}",
        "",
        "Vehicle Statistics",
        "Vehicle ID\tSample Count\tMin Speed (km/h)\tMax Speed (km/h)\tAvg Speed (km/h)\t"
        "Exceedance Count\tExceedance Rate\tGPS Sample Count\tGPS Coverage",
    )

    for vehicle, samples in sorted(vehicles.items()):
        speeds = [speed for speed, _ in samples.values()]
        count = len(speeds)
        exceeded = sum(speed > THRESHOLD for speed in speeds)
        gps_count = sum(gps is not None for _, gps in samples.values())
        average = sum(speeds) / count
        yield (
            f"{vehicle}\t{count}\t{min(speeds):.2f}\t{max(speeds):.2f}\t{average:.2f}\t"
            f"{exceeded}\t{exceeded / count:.2%}\t{gps_count}\t{gps_count / count:.2%}"
        )

    yield ""
    yield "Speed Exceedances"
    yield "Line\tVehicle ID\tTimestamp (UTC)\tSpeed (km/h)\tExcess (km/h)\tLatitude\tLongitude"
    for line, vehicle, timestamp, speed, gps in exceedances:
        coordinates = "N/A\tN/A" if gps is None else f"{gps[0]:.6f}\t{gps[1]:.6f}"
        yield f"{line}\t{vehicle}\t{timestamp}\t{speed:.2f}\t{speed - THRESHOLD:.2f}\t{coordinates}"

    yield from ("", "Record Diagnostics", "None")


def verify_report(csv_path, report_path, manifest, vehicles, exceedances):
    raw = Path(report_path).read_bytes()
    lf = raw.replace(b"\r\n", b"\n")
    require(lf.endswith(b"\n") and b"\r" not in lf, "Report: unexpected newline format")
    actual = lf[:-1].decode("utf-8").split("\n")
    expected = expected_report(csv_path, report_path, manifest, vehicles, exceedances)
    for number, (found, wanted) in enumerate(zip_longest(actual, expected), start=1):
        if found != wanted:
            raise ValueError(f"Report line {number}: expected {wanted!r}, got {found!r}")
    return {
        "report_bytes": len(raw),
        "report_sha256": hashlib.sha256(raw).hexdigest(),
        "report_lf_sha256": hashlib.sha256(lf).hexdigest(),
        "report_sections_checked": 5,
        "report_vehicle_rows_checked": len(vehicles),
        "report_vehicle_metrics_per_row": 8,
        "report_exceedance_rows_checked": len(exceedances),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", help="CSV path spelled as passed to the CLI if checking a report")
    parser.add_argument("--vehicles", type=int, default=1000, help="Expected vehicle count")
    parser.add_argument("--report", help="Report path spelled as passed to the CLI")
    args = parser.parse_args()
    if not 1 <= args.vehicles <= 1000:
        parser.error("--vehicles must be in [1, 1000]")
    try:
        manifest, vehicles, exceedances = read_dataset(args.csv, args.vehicles)
        if args.report is not None:
            manifest.update(verify_report(args.csv, args.report, manifest, vehicles, exceedances))
    except (OSError, ValueError, csv.Error) as error:
        parser.exit(1, f"Validation failed: {error}\n")
    print(json.dumps(manifest, indent=2, sort_keys=True))


if __name__ == "__main__":
    main()

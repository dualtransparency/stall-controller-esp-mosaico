#!/usr/bin/env python3
"""Convert recorded JSONL or capture the Stall Controller CDC0 text stream."""
import argparse
import csv
import datetime
import json
import math
import sys
import time
from pathlib import Path

FIELDS = ("schema seq uptime_ms pump bme temp_c rh_pct pressure_hpa gas_model gas "
          "eco2_ppm tvoc_ppb mics ox_raw red_raw power_raw nh3_est_ppm co_est_ppm "
          "ch4_est_ppm dust dust_adc dust_vo_mv").split()
STATUS = {"bme", "gas_model", "gas", "mics", "dust"}


def parse(line):
    line = line.strip()
    if line.startswith("STALL "):
        line = line[6:]
    record = json.loads(line)
    if not isinstance(record, dict) or any(k not in record for k in FIELDS):
        raise ValueError("incomplete stall record")
    if record["schema"] != 1 or record["pump"] != "disabled":
        raise ValueError("unsupported record schema or pump mode")
    for k in ("uptime_ms", "seq"):
        if type(record[k]) is not int or record[k] < 0:
            raise ValueError(f"invalid {k}")
    for k in STATUS:
        if not isinstance(record[k], str) or not record[k]:
            raise ValueError(f"invalid {k}")
    for k in FIELDS[5:]:
        if k in STATUS or record[k] is None:
            continue
        if type(record[k]) not in (float, int) or not math.isfinite(record[k]):
            raise ValueError(f"invalid {k}")
    return record


def main():
    p = argparse.ArgumentParser(description=__doc__)
    mode = p.add_mutually_exclusive_group(required=True)
    mode.add_argument("--input", type=Path, help="one downloaded JSONL segment or sample")
    mode.add_argument("--port", help="CDC0 text port of the RUNNING Stall application")
    p.add_argument("--seconds", type=int, default=20)
    p.add_argument("--out", required=True, type=Path, help="new CSV path")
    p.add_argument("--device", required=True, help="board serial or field ID")
    p.add_argument("--position", required=True, help="e.g. front-door or bench")
    args = p.parse_args()
    if args.seconds <= 0:
        p.error("--seconds must be positive")
    live = bool(args.port)
    if live:
        import serial
        source = serial.Serial(args.port, 115200, timeout=0.5, exclusive=True)
    else:
        source = args.input.open("rb")

    received = 0
    previous = None
    with source, args.out.open("x", newline="", encoding="utf-8-sig") as out:
        cols = ["device", "position", "source", "host_received_utc"] + FIELDS
        writer = csv.DictWriter(out, fieldnames=cols)
        writer.writeheader()
        end = time.monotonic() + args.seconds
        while not live or time.monotonic() < end:
            raw = source.readline()
            if not raw:
                if live:
                    continue
                break
            if live and not raw.startswith(b"STALL "):
                continue
            try:
                record = parse(raw.decode("utf-8"))
            except (UnicodeError, ValueError) as exc:
                print(f"invalid line after {received} records: {exc}", file=sys.stderr)
                return 2
            seq = record["seq"]
            if previous is not None and seq != previous + (1 if live else 5):
                print(f"sequence discontinuity {previous} -> {seq}", file=sys.stderr)
            previous = seq
            stamp = datetime.datetime.now(datetime.timezone.utc).isoformat() if live else ""
            row = {k: record[k] for k in FIELDS}
            writer.writerow(dict(row, device=args.device, position=args.position,
                                 source="usb-live" if live else args.input.name,
                                 host_received_utc=stamp))
            out.flush()
            received += 1
    print(f"{received} records -> {args.out}", file=sys.stderr)
    return 0 if received else 1


if __name__ == "__main__":
    sys.exit(main())

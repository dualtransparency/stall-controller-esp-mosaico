#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
testdir=$(mktemp -d)
trap 'rm -rf "$testdir"' EXIT
cc_flags=(-std=c11 -O2 -Wall -Wextra -Werror -Ifirmware/main -Itests/include)
cc "${cc_flags[@]}" tests/env_test.c firmware/main/{environment.c,record.c,bosch/bme280.c} -lm -o "$testdir/env"
"$testdir/env"
touch "$testdir/sdkconfig.h"
for baseline in 0 1000; do
    cc "${cc_flags[@]}" -I"$testdir" -DCONFIG_STALL_MICS_RED_BASELINE="$baseline" \
        tests/mics_test.c firmware/main/mics.c -lm -o "$testdir/mics"
    "$testdir/mics"
done
cc "${cc_flags[@]}" -Itests/session_stubs -D_POSIX_C_SOURCE=200809L \
    '-DLOG_DIR="logs"' -Dfsync=test_fsync tests/session_test.c firmware/main/session.c -o "$testdir/session"
for scenario in mount-error not-directory rollover removed sync-failed; do
    mkdir "$testdir/$scenario"
    (cd "$testdir/$scenario" && "$testdir/session" "$scenario")
done
(cd "$testdir/rollover" && "$testdir/session" restart)
cc "${cc_flags[@]}" tests/record_test.c firmware/main/record.c -lm -o "$testdir/record"
"$testdir/record" > "$testdir/generated.jsonl"
cmp samples/bench-simulated.jsonl "$testdir/generated.jsonl"
python3 tools/export_csv.py --input "$testdir/generated.jsonl" --out "$testdir/table.csv" \
    --device SIMULATED --position bench
python3 - "$testdir/table.csv" <<'PY'
import csv
import sys
with open(sys.argv[1], encoding="utf-8-sig") as f:
    rows = list(csv.DictReader(f))
assert len(rows) == 3
assert [r["seq"] for r in rows] == ["0", "5", "1805"]
assert rows[0]["temp_c"] == "" and rows[1]["temp_c"] == "-1.0"
assert rows[2]["eco2_ppm"] == "445" and rows[2]["temp_c"] == ""
assert all(not r["host_received_utc"] and r["pump"] == "disabled" for r in rows)
PY
printf '%s\n' 'PASS: environment, both MiCS profiles, session storage, firmware JSON, sample fixture and CSV export'

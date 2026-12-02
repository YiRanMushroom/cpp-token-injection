#!/bin/bash
# Redo the whole benchmark from scratch, one compile at a time:
#   bench/run_all.sh [OUTDIR] [extra run.py options, e.g. --cxx /path/to/g++]
# Generates the sources, checks every variant at N = 100, times everything (fresh results.json),
# runs -ftime-report for the largest T cases, writes OUTDIR/tables.md and copies the raw results to bench/results/.
set -e
here=$(cd "$(dirname "$0")" && pwd)
out=${1:-/opt/p3294/scratch/bench/gen}
shift || true
python3 "$here/gen.py" "$out"
uptime | tee "$out/uptime-start.txt"
python3 "$here/run.py" "$out" --check "$@"
python3 "$here/run.py" "$out" --fresh "$@"
python3 "$here/run.py" "$out" --time-report "$@"
uptime | tee "$out/uptime-end.txt"
python3 "$here/report.py" "$out" > "$out/tables.md"
mkdir -p "$here/results/timereport"
cp "$out/results.json" "$out/timereport.json" "$out/check.json" "$out/tables.md" \
   "$out/uptime-start.txt" "$out/uptime-end.txt" "$here/results/"
cp "$out"/timereport/*.txt "$here/results/timereport/"
echo "tables: $out/tables.md"

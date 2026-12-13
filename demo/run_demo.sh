#!/usr/bin/env bash
# Runs the full acceptance demo: three runs = two restarts. Usage: demo/run_demo.sh
set -euo pipefail
cd "$(dirname "$0")/.."
APP="${APP:-./build/workshop_app}"   # Windows/MinGW: APP=./build/workshop_app.exe demo/run_demo.sh
DATA=demo/demo_data.txt
STUDENTS=data/students.txt
rm -f "$DATA" "$DATA.tmp"
echo "===== Run 1 =====";                       "$APP" "$DATA" "$STUDENTS" < demo/demo_part1.txt
echo; echo "===== Run 2 (after restart) =====";   "$APP" "$DATA" "$STUDENTS" < demo/demo_part2.txt
echo; echo "===== Run 3 (after restart) =====";   "$APP" "$DATA" "$STUDENTS" < demo/demo_part3.txt
echo; echo "===== Final data file =====";         cat "$DATA"

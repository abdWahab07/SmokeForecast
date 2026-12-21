#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
tier="${1:-S}"
members="${2:-1}"
reps="${3:-3}"
python3 scripts/generate_standin.py --tier "$tier" --members 16
./build/smogcast --mode serial --tier "$tier" --data "data/standin/$tier" --out "results/csv/serial_$tier" --members "$members" --reps "$reps"

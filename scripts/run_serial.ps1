$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

$tier = if ($args.Count -ge 1) { $args[0] } else { "S" }
$members = if ($args.Count -ge 2) { $args[1] } else { "1" }
$reps = if ($args.Count -ge 3) { $args[2] } else { "3" }

py -3 scripts/generate_standin.py --tier $tier --members 16
& .\build\smogcast.exe --mode serial --tier $tier --data "data/standin/$tier" --out "results/csv/serial_$tier" --members $members --reps $reps

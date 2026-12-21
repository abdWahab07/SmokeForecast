#!/usr/bin/env python3
"""Generate a clearly labeled STAND-IN dataset for SmogCast development.

This is NOT the instructor generator and NOT real Lahore observations.
Replace this directory with the official synthetic data when it is available.
"""

from __future__ import annotations

import argparse
import math
import struct
from pathlib import Path

TIERS = {
    "S": (120, 120, 1000.0),
    "M": (480, 480, 250.0),
    "L": (1200, 1200, 100.0),
    "XL": (2400, 2400, 50.0),
}

HOURS = 48
N_DISTRICTS = 9
LABEL = (
    "STAND-IN synthetic dataset for SmogCast development. "
    "NOT instructor data. NOT real observations."
)


def halo_index(i: int, j: int, nx: int) -> int:
    return i * (nx + 2) + j


def write_doubles(path: Path, values: list[float]) -> None:
    path.write_bytes(struct.pack("<" + "d" * len(values), *values))


def write_ints(path: Path, values: list[int]) -> None:
    path.write_bytes(struct.pack("<" + "i" * len(values), *values))


def district_id(i: int, j: int, nx: int, ny: int) -> int:
    # 3x3 blocks over the interior, numbered 0..8 from south-west to north-east.
    row = min(2, (i - 1) * 3 // ny)
    col = min(2, (j - 1) * 3 // nx)
    return row * 3 + col


def generate(tier: str, n_members: int, out_dir: Path) -> None:
    nx, ny, dx = TIERS[tier]
    n = (nx + 2) * (ny + 2)
    out_dir.mkdir(parents=True, exist_ok=True)

    C0 = [0.0] * n
    pop = [0.0] * n
    dist = [-1] * n
    traffic = [0.0] * n
    industry = [0.0] * n

    cx = (nx + 1) / 2.0
    cy = (ny + 1) / 2.0
    sigma = nx / 6.0

    for i in range(1, ny + 1):
        for j in range(1, nx + 1):
            k = halo_index(i, j, nx)
            # Interior ids are 1-based to match the C++ halo layout.
            x = (j - cx) / sigma
            y = (i - cy) / sigma
            urban = math.exp(-(x * x + y * y))
            C0[k] = 35.0 + 25.0 * urban
            pop[k] = 20.0 + 400.0 * urban
            dist[k] = district_id(i, j, nx, ny)
            traffic[k] = 0.0008 + 0.0025 * urban
            # A few kiln/industry hotspots, deterministic.
            if (i * 17 + j * 13) % 97 == 0:
                industry[k] = 0.01
            elif (i * 11 + j * 7) % 53 == 0:
                industry[k] = 0.004

    write_doubles(out_dir / "C0.bin", C0)
    write_doubles(out_dir / "population.bin", pop)
    write_ints(out_dir / "district.bin", dist)
    write_doubles(out_dir / "S_traffic.bin", traffic)
    write_doubles(out_dir / "S_industry.bin", industry)

    for hour in range(HOURS):
        crop = [0.0] * n
        # Evening peak of a synthetic crop-burning band on the eastern edge.
        evening = 0.5 + 0.5 * math.sin((hour - 10) / 24.0 * 2.0 * math.pi)
        band = max(1, nx // 20)
        for i in range(1, ny + 1):
            for j in range(nx - band + 1, nx + 1):
                crop[halo_index(i, j, nx)] = 0.006 * evening
        write_doubles(out_dir / f"S_crop_{hour}.bin", crop)

    winds_path = out_dir / "winds.csv"
    with winds_path.open("w", encoding="utf-8", newline="\n") as f:
        f.write("member,hour,u_m_s,v_m_s\n")
        for m in range(n_members):
            for hour in range(HOURS):
                # Base wind is light and slowly varying; members are perturbed
                # but stay inside the brief limit of 3 m/s.
                base_u = 1.2 * math.sin(hour / 7.0) - 0.4
                base_v = 0.8 * math.cos(hour / 9.0)
                du = 0.15 * math.sin(0.7 * m + 0.2 * hour)
                dv = 0.15 * math.cos(0.5 * m + 0.3 * hour)
                u = max(-3.0, min(3.0, base_u + du))
                v = max(-3.0, min(3.0, base_v + dv))
                f.write(f"{m},{hour},{u:.6f},{v:.6f}\n")

    meta = out_dir / "meta.txt"
    meta.write_text(
        "\n".join(
            [
                f"tier={tier}",
                f"nx={nx}",
                f"ny={ny}",
                f"dx_m={dx}",
                f"n_members={n_members}",
                f"label={LABEL}",
                "generator=scripts/generate_standin.py",
                "",
            ]
        ),
        encoding="utf-8",
    )
    (out_dir / "README.md").write_text(
        "# Stand-in dataset\n\n"
        + LABEL
        + "\n\nUse this only until the instructor generator is available.\n",
        encoding="utf-8",
    )


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--tier", choices=sorted(TIERS), default="S")
    parser.add_argument("--members", type=int, default=16)
    parser.add_argument("--out", default=None)
    args = parser.parse_args()
    out = Path(args.out) if args.out else Path("data/standin") / args.tier
    generate(args.tier, args.members, out)
    print(f"Wrote stand-in data to {out}")


if __name__ == "__main__":
    main()

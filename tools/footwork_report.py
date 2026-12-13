"""Summarize the 60 Hz boot traces written by tools/verify.ps1. Standard library only."""
import argparse
import csv
import math
from pathlib import Path
import statistics

DIRECTIONS = ("Forward", "Forward right", "Right", "Back right", "Backward",
              "Back left", "Left", "Forward left")


def contacts(path):
    """Match the loaded heel/forefoot test in src/footwork_check.cpp."""
    by_shot = [dict() for _ in DIRECTIONS]
    with path.open(newline="", encoding="utf-8") as file:
        for row in csv.DictReader(file):
            shot, frame, side = (int(row[k]) for k in ("shot", "t", "side"))
            if not (0 <= shot < len(by_shot) and 22 <= frame <= 92):
                continue
            trace = by_shot[shot]
            if (frame, side) in trace or side not in (0, 1):
                raise ValueError(f"{path} has invalid boot samples in shot {shot}")
            trace[frame, side] = {k: float(v) for k, v in row.items()}
    for shot, trace in enumerate(by_shot):
        if len(trace) != 142:
            raise ValueError(f"{path} has an incomplete shot {shot}. Use a full --footwork run.")
        distances = []
        for t in range(23, 93):
            for side in range(2):
                a, b = trace[t-1, side], trace[t, side]
                if max(a["clearance"], b["clearance"]) >= .015:
                    continue
                foot = "heel" if a["heelY"] + b["heelY"] < a["ballY"] + b["ballY"] else "ball"
                shift = math.hypot(*(b[foot+axis] - a[foot+axis] for axis in "XZ"))
                distances.append(shift * 1000)
        if not distances or not all(map(math.isfinite, distances)):
            raise ValueError(f"{path} has no valid contacts for shot {shot}")
        yield distances


def report(path):
    print(f"\n{path.name}   mm per 60 Hz frame pair")
    print(f'{"Direction":16} {"Pairs":>6} {"Mean":>8} {"P95":>8} {"Max":>8}')
    for name, shifts in zip(DIRECTIONS, contacts(path)):
        p95 = statistics.quantiles(shifts, n=100, method="inclusive")[94] if len(shifts)>1 else shifts[0]
        print(f"{name:16} {len(shifts):6} {statistics.mean(shifts):8.2f} {p95:8.2f} {max(shifts):8.2f}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths", type=Path, nargs="+", help="Release check folder or footwork.csv")
    for path in parser.parse_args().paths:
        if path.is_dir():
            for speed in ("walk", "run"):
                report(path / f"motion-{speed}.csv")
        else:
            report(path)


if __name__ == "__main__":
    main()

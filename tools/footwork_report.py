"""Summarize the 60 Hz boot and upper-body traces from tools/verify.ps1. Standard library only."""
import argparse
import csv
import math
from pathlib import Path
import statistics

DIRECTIONS = ("Forward", "Forward right", "Right", "Back right", "Backward",
              "Back left", "Left", "Forward left")
WEAPONS = ("Dawnfire", "Rose Talons", "Meridian")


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
        p95 = statistics.quantiles(shifts, n=100, method="inclusive")[94] if len(shifts) > 1 else shifts[0]
        print(f"{name:16} {len(shifts):6} {statistics.mean(shifts):8.2f} {p95:8.2f} {max(shifts):8.2f}")


def posture(path):
    """Measure relative to the hero. Use the same steady window as postureScan."""
    takes = {}
    with path.open(newline="", encoding="utf-8") as file:
        for row in csv.DictReader(file):
            key = int(row["arm"]), int(row["shot"])
            take = takes.setdefault(key, [])
            if int(row["frame"]) != len(take):
                raise ValueError(f"{path} has missing or repeated frames in {key}")
            take.append({k: float(v) for k, v in row.items()})

    def peak(rows, part):
        axes = [part + axis for axis in "XYZ"]
        return 100 * max(math.sqrt(sum((a[k] - b[k])**2 for k in axes))
                         for a, b in zip(rows, rows[1:]))

    print(f"\n{path.name}   shoulder turn and trunk pitch in degrees")
    print("Gait   Loadout         Shoulder range     Counter-turns    Retreat pitch")
    for arm, name in enumerate(WEAPONS):
        for gait, start in (("Walk", 0), ("Run", 8)):
            ranges = []
            counter = 0
            for i in range(8):
                rows = takes[arm, start + i][42:121]
                if len(rows) != 79:
                    raise ValueError(f"{path} has an incomplete {gait} sample for {name}")
                shoulders = [r["shoulder"] for r in rows]
                ranges.append(max(shoulders) - min(shoulders))
                mean = statistics.mean(shoulders)
                # A negative covariance means the shoulders turn against the hips.
                counter += sum((r["shoulder"] - mean) * r["hip"] for r in rows) < 0
                if i == 4:
                    back = statistics.mean(r["lean"] for r in rows)
            print(f"{gait:6} {name:16} {min(ranges):8.2f} to {max(ranges):6.2f}"
                  f"{counter:12}/8 {back:16.2f}")
    print("\nSudden reversal   peak movement per 60 Hz frame pair in cm")
    print("Loadout              Head above hips     Primary socket")
    for arm, name in enumerate(WEAPONS):
        rows = takes[arm, 17]
        if len(rows) != 180:
            raise ValueError(f"{path} has an incomplete reversal for {name}")
        print(f'{name:16} {peak(rows, "head"):19.2f} {peak(rows, "prop"):18.2f}')


def transitions(path, columns):
    """Use maxima here. One sudden pop can disappear in the mean."""
    with path.open(newline="", encoding="utf-8") as file:
        rows = list(csv.DictReader(file))
    print(f"\n{path.name}   peak per adjacent frame pair")
    print(f'{"Hz":>5} {"Cases":>8}' + "".join(f"{label:>15}" for label, _, _ in columns))
    rates = {int(row.get("hz") or row["rate"]) for row in rows}
    for rate in sorted(rates):
        group = [r for r in rows if int(r.get("hz") or r["rate"]) == rate]
        peaks = (max(float(r[key]) for r in group) * scale for _, key, scale in columns)
        print(f"{rate:5} {len(group):8}" + "".join(f"{v:15.2f}" for v in peaks))


def analyze(path):
    with path.open(encoding="utf-8") as file:
        fields = next(csv.reader(file), ())
    if "loaded" in fields and "entry" in fields:
        transitions(path, [("Rolling mm", "peak", 1), ("Loaded mm", "loaded", 1),
                           ("Knee deg", "knee", 1)])
    elif "combo" in fields and "peak" in fields:
        transitions(path, [("Rolling mm", "peak", 1)])
    elif "cancel" in fields:
        transitions(path, [("Pelvis deg", "hip", 1), ("Shoulders deg", "shoulder", 1),
                           ("Visor deg", "look", 1), ("Head cm", "head", 100)])
    elif "shoulder" in fields:
        posture(path)
    else:
        report(path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths", type=Path, nargs="+", help="Release check folder or CSV file")
    for path in parser.parse_args().paths:
        if path.is_dir():
            for speed in ("walk", "run"):
                report(path / f"motion-{speed}.csv")
            for name in ("motion-body-scan", "motion-cancels", "motion-combo-scan"):
                scan = path / (name + ".csv")
                if scan.is_file():
                    analyze(scan)
        else:
            analyze(path)


if __name__ == "__main__":
    main()

"""Independent feasibility screen. No junction or photometric qualification.

Scale the tabulated hot DC endpoint flux linearly below test current. This
assumption neglects current droop, chromaticity/bin variation and local heat.
The useful lumen target applies at the fixture exit, before room reflections.
"""
import csv
import itertools
import math
from pathlib import Path

OUT = Path(__file__).resolve().parents[1] / "results" / "ambient_trade.csv"
TARGET = 1500
CHANNELS = [(1800, 587, 17.6), (4000, 933, 18.2)]
FIELDS = ["cct_K", "extraction", "current_A_per_chip", "chips_for_target",
          "two_chip_delivered_lm", "LED_W_at_target", "linear_24V_W_at_target",
          "sink_K_per_W_at_30K_rise_all_heat"]

def evaluate():
    for (cct, lumens, vf), eta, current in itertools.product(
        CHANNELS, (0.55, 0.70, 0.85), (0.166, 0.33, 0.5)
    ):
        per_chip = lumens * current / 0.5 * eta
        total_current = TARGET * 0.5 / (lumens * eta)
        yield [cct, eta, current, math.ceil(TARGET / per_chip),
               round(2 * per_chip, 1), round(total_current * vf, 2),
               round(total_current * 24, 2), round(30 / (total_current * vf), 3)]

if __name__ == "__main__":
    data = list(evaluate())
    assert all(row[3] >= 2 and row[4] > 0 and row[6] > row[5] for row in data)
    assert next(r for r in data if r[:3] == [1800, 0.70, 0.5])[3] == 4
    with OUT.open("w", newline="") as fp:
        writer = csv.writer(fp, lineterminator="\n")
        writer.writerow(FIELDS)
        writer.writerows(data)
    print(f"{len(data)} ambient design points; output {OUT.name}")

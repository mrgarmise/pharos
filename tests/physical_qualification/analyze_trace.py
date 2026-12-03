"""Screen a steady DC-coupled optical or current trace exported to CSV.

Input units are arbitrary but linear, zero-referenced and constant through a run.
A result is conditional on separately documented bandwidth and calibration.
"""
import argparse
import csv
import json
import math
import statistics


def analyze(rows, dark, uncertainty, clip):
    if not all(map(math.isfinite, (dark, uncertainty, clip))) or uncertainty <= 0 or clip <= dark:
        raise ValueError("invalid calibration")
    times, corrected = [], []
    for timestamp, raw in rows:
        if not math.isfinite(timestamp) or not math.isfinite(raw) or raw >= clip:
            raise ValueError("nonfinite or clipped capture")
        if times and timestamp <= times[-1]:
            raise ValueError("time must increase")
        times.append(timestamp)
        corrected.append(raw - dark)
    if len(times) < 3:
        raise ValueError("need at least three samples")
    dt = [right - left for left, right in zip(times, times[1:])]
    interval = statistics.median(dt)
    if any(abs(delta / interval - 1) > .05 for delta in dt):
        raise ValueError("sample clock irregularity exceeds 5%")
    low, high = min(corrected), max(corrected)
    mean = statistics.mean(corrected)
    if mean <= uncertainty:
        raise ValueError("mean unresolved above zero")
    # Worst-case point error of +/- uncertainty, covering noise, drift and calibration.
    upper = 100 * (high - low + 2 * uncertainty) / (mean - uncertainty)
    return dict(samples=len(times), duration_s=times[-1]-times[0], sample_rate_hz=1/interval,
                min_corrected=low, mean_corrected=mean, max_corrected=high,
                resolved_above_zero=low > uncertainty,
                peak_to_peak_over_mean_percent=100*(high-low)/mean,
                michelson_percent=100*(high-low)/(high+low) if low > 0 else None,
                conservative_upper_pp_percent=upper,
                within_one_percent_screen=bool(low > uncertainty and upper < 1))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv")
    for name in ["dark", "uncertainty", "clip"]:
        parser.add_argument("--" + name, type=float, required=True)
    args = parser.parse_args()
    with open(args.csv, newline="") as stream:
        result = analyze(((float(r["time_s"]), float(r["signal"])) for r in csv.DictReader(stream)),
                         args.dark, args.uncertainty, args.clip)
    print(json.dumps(result, indent=2, allow_nan=False))


if __name__ == "__main__":
    main()

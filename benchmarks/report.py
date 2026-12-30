"""Run alternating benchmark pairs and render the stored median timings."""
import csv
import io
import statistics
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
NAMES = ("before", "after")


def measure(paths):
    rows = {name: [] for name in NAMES}
    for order in [(0, 1), (1, 0), (0, 1)]:
        for i in order:
            output = subprocess.check_output([paths[i]], text=True)
            rows[NAMES[i]].append(list(csv.DictReader(io.StringIO(output))))
    for name, runs in rows.items():
        with (ROOT / (name + ".csv")).open("w", newline="") as stream:
            writer = csv.DictWriter(stream, fieldnames=runs[0][0], lineterminator="\n")
            writer.writeheader()
            for group in zip(*runs, strict=True):
                row = group[0].copy()
                for key, statistic in [("min_us", min), ("median_us", statistics.median),
                                       ("max_us", max)]:
                    row[key] = statistic(float(item[key]) for item in group)
                writer.writerow(row)


def chart(name, title, labels):
    data = []
    for version in NAMES:
        with (ROOT / (version + ".csv")).open() as stream:
            data.append({(r["shape"], r["operation"]): float(r["median_us"])
                         for r in csv.DictReader(stream)})
    if data[0].keys() != data[1].keys():
        raise ValueError("Mismatched workloads")
    cells = [(s, op, data[0][s, op], data[1][s, op]) for s, op in data[0] if op in labels]
    h = 108 + 28*len(cells)
    svg = [f'<svg xmlns="http://www.w3.org/2000/svg" width="780" height="{h}" role="img">',
           f'<title>{title}</title>', '<rect width="100%" height="100%" fill="#f7fafc"/>',
           '<g font-family="sans-serif" fill="#163248" font-size="14">',
           f'<text x="20" y="30" font-size="20" font-weight="bold">{title}</text>',
           '<text x="20" y="56">Register</text><text x="140" y="56">Operation</text>',
           '<text x="300" y="56">Before / after time (linear scale)</text>']
    scale = 365/max(a/b for _, _, a, b in cells)
    for i, (shape, op, a, b) in enumerate(cells):
        y = 81 + i*28
        svg += [f'<text x="20" y="{y}">{shape}</text><text x="140" y="{y}">{op}</text>',
                f'<rect x="300" y="{y-13}" width="{scale*a/b:.2f}" height="16" fill="#00796f"/>',
                f'<text x="690" y="{y}">{a/b:.2f}×</text>']
        print(shape, op, a, b, round(a/b, 2))
    svg.append('</g></svg>')
    (ROOT / (name + ".svg")).write_text("\n".join(svg)+"\n", encoding="utf-8")


if __name__ == "__main__":
    if len(sys.argv) == 3:
        measure(sys.argv[1:])
    elif len(sys.argv) != 1:
        raise SystemExit("report.py [baseline_executable optimized_executable]")
    chart("gates", "Gate speedup by wire position", {"F_first", "F_last", "Z_first", "Z_last"})
    chart("circuits", "Controlled phase and complete circuit speedup",
          {"controlled_phase", "circuit_4", "circuit_32"})

"""Compare dense_coding output against the thesis reconstruction's messages.csv."""
import csv
import math
import sys
from collections import defaultdict


def read(path):
    with open(path, newline="", encoding="utf-8-sig") as stream:
        return list(csv.DictReader(stream))


def compare(reference, actual):
    if len(reference) != 214 or len(actual) != 214:
        raise ValueError("Expected 214 rows per file")
    seen = set()
    groups = defaultdict(list)
    for old, new in zip(reference, actual):
        key = tuple(old[k] for k in ("family", "size", "message"))
        if key in seen:
            raise ValueError(f"Duplicate label {key}")
        seen.add(key)
        for field in ("family", "size", "message", "wire_outcome", "decoded", "result"):
            if old[field] != new[field] or new["result"] != "PASS":
                raise ValueError(f"Mismatch at {key}, field {field}")
        p = float(new["probability"])
        errors = (abs(p-1), abs(p-float(old["probability"])), abs(1-float(new["overlap"])),
                  abs(float(new["cross"])), abs(float(new["amplitude_error"])))
        if not all(math.isfinite(x) and x < 1e-12 for x in errors):
            raise ValueError(f"Tolerance exceeded at {key}: {errors}")
        groups[key[0]].append(errors)
    print("family cases max|p-1| max|p-ref| max|1-overlap| max_cross max_amplitude_error")
    for family, rows in groups.items():
        print(family, len(rows), *(f"{max(col):.3g}" for col in zip(*rows)))


if __name__ == "__main__":
    compare(read(sys.argv[1]), read(sys.argv[2]))

import csv, statistics, sys
from collections import defaultdict

runs = defaultdict(list)
with open(sys.argv[1], encoding="utf-8") as f:
    for _, comp, op, n, us in csv.reader(f):
        runs[(comp, op, int(n))].append(float(us))

print("component,operation,n,runs,median_us,min_us,max_us")
for (comp, op, n), v in sorted(runs.items()):
    print(comp, op, n, len(v), statistics.median(v), min(v), max(v), sep=",")

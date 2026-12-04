import csv, collections
import matplotlib.pyplot as plt

rows = list(csv.DictReader(open("results.csv")))
by_size = collections.defaultdict(list)
for r in rows:
    by_size[int(r["size"])].append((int(r["threads"]), float(r["speedup"])))

for n, pts in sorted(by_size.items()):
    plt.plot([p[0] for p in pts], [p[1] for p in pts], marker="o", label=f"n={n:,}")
t = sorted({int(r["threads"]) for r in rows})
plt.plot(t, t, "--", color="gray", label="Ideal speedup")
plt.xlabel("Number of threads"); plt.ylabel("Speedup")
plt.title("Parallel Merge Sort: Speedup vs Threads")
plt.legend(); plt.grid(True); plt.savefig("speedup.png", dpi=200)

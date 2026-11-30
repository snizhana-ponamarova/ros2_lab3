from pathlib import Path
import csv
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

root = Path("results")
def read(case):
    with (root / f"{case}.csv").open() as f:
        rows = list(csv.DictReader(f))
    return {key: [float(r[key]) for r in rows] for key in rows[0]}

def plot(cases, title, output):
    fig, axes = plt.subplots(2, 1, figsize=(10, 7), sharex=True)
    for case, label in cases:
        data = read(case)
        axes[0].plot(data["time"], data["position"], label=label)
        axes[1].plot(data["time"], data["velocity"], label=label)
    axes[0].plot(data["time"], data["target"], "k--", label="Target", linewidth=1)
    axes[0].set_ylabel("Position, rad")
    axes[1].set_ylabel("Velocity, rad/s")
    axes[1].set_xlabel("Time, s")
    for ax in axes:
        ax.grid(True, alpha=0.3)
        ax.legend(loc="best")
    fig.suptitle(title)
    fig.tight_layout()
    fig.savefig(root / output, dpi=160)
    plt.close(fig)
    print("Saved:", root / output)

plot([("no_delay", "No delay"), ("with_delay", "With delay"), ("compensated", "With predictor")], "P controller: influence of delay and compensation", "comparison.png")
for case, label in [("no_delay", "No delay"), ("with_delay", "With delay"), ("compensated", "With predictor")]:
    plot([(case, label)], label, case + ".png")
if (root / "kp_2.csv").exists():
    plot([("kp_2", "Kp = 2"), ("with_delay", "Kp = 5 (default)"), ("kp_8", "Kp = 8")], "Influence of gain", "gain_sweep.png")
    plot([("period_25ms", "T = 25 ms, delay = 150 ms"), ("with_delay", "T = 50 ms, delay = 150 ms")], "Influence of sampling period (fixed delay)", "period_sweep.png")
    plot([("delay_100ms", "Delay = 100 ms"), ("with_delay", "Delay = 150 ms"), ("delay_250ms", "Delay = 250 ms")], "Influence of loop delay", "delay_sweep.png")
    plot([("period_100ms", "T = 100 ms, delay = 200 ms"), ("with_delay", "T = 50 ms, delay = 150 ms")], "Combined period and delay change", "combined_sweep.png")

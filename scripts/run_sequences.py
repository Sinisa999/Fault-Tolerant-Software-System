import argparse
import csv
import subprocess
import sys
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

ROOT = Path(__file__).resolve().parent.parent


def main():
    parser = argparse.ArgumentParser(description="Pokrece sve ulazne sekvence iz configs/")
    parser.add_argument("--exe", type=Path, default=ROOT / "build" / "ftpid.exe")
    parser.add_argument("--out", type=Path, default=ROOT / "results" / "milestone1")
    args = parser.parse_args()
    if not args.exe.exists():
        sys.exit(f"Nema programa {args.exe}; prvo uradi build.")

    configs = sorted((ROOT / "configs").glob("*.cfg"))
    fig, axes = plt.subplots(len(configs), 2, figsize=(12, 2.6 * len(configs)),
                             layout="constrained")
    rows = []
    for (ax_speed, ax_control), config in zip(axes, configs):
        log = args.out / f"{config.stem}.csv"
        subprocess.run([args.exe, "--config", config, "--realtime", "0", "--log", log],
                       check=True, stdout=subprocess.DEVNULL)
        _, t, setpoint, output, control = np.loadtxt(log, delimiter=",", skiprows=1, unpack=True)

        error = setpoint - output
        tail = t >= t[-1] - 0.5
        rows.append([config.stem, len(t), f"{np.sqrt(np.mean(error**2)):.3f}",
                     f"{np.abs(error[tail]).max():.4f}", f"{control.min():.2f}",
                     f"{control.max():.2f}"])

        ax_speed.plot(t, setpoint, "--", color="#666666", label="setpoint")
        ax_speed.plot(t, output, color="#1f77b4", label="izlaz")
        ax_speed.set(title=config.stem, ylabel="brzina [rad/s]")
        ax_control.step(t, control, where="post", color="#d95f02")
        ax_control.set(title=f"{config.stem}: upravljački signal", ylabel="napon [V]")
        for ax in (ax_speed, ax_control):
            ax.grid(alpha=0.3)
    axes[0, 0].legend()
    for ax in axes[-1]:
        ax.set_xlabel("vreme [s]")
    fig.savefig(args.out / "sequences.png", dpi=130)

    header = ["sekvenca", "iteracija", "RMS_greska", "max_greska_zadnjih_0.5s", "u_min", "u_max"]
    with open(args.out / "summary.csv", "w", newline="", encoding="utf-8") as file:
        csv.writer(file).writerows([header, *rows])
    for row in [header, *rows]:
        print("  ".join(str(cell).ljust(max(len(header[i]), 13)) for i, cell in enumerate(row)))
    print(f"Rezultati: {args.out}")


if __name__ == "__main__":
    main()

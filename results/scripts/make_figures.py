"""Figures 4.3-4.5 and 4.7-4.9 of Chapter 4, redrawn from the logs of the reruns.

Usage (from the repository root):  python3 -I results/scripts/make_figures.py
Reads results/logs/log_<run>.csv; writes one vector PDF per panel to results/figures/
(fig4_<n>a.pdf: camera velocity, fig4_<n>b.pdf: pose error, fig4_<n>c.pdf: feature error)
and a PNG preview of each figure to results/figures/preview/.
Each panel is drawn at its printed size, a third of a 16 cm text width.
"""
import csv
import os

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
from matplotlib.ticker import LogLocator, NullFormatter  # noqa: E402
from PIL import Image  # noqa: E402

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
OUT = os.path.join(ROOT, "figures")
PREVIEW = os.path.join(OUT, "preview")

FIGURES = {          # figure number -> run
    "4_3": "v1_clean", "4_4": "v2_clean", "4_5": "v3fo_clean",
    "4_7": "v1_occ", "4_8": "v2_occ", "4_9": "v3fo_occ",
}
COLOURS = ("#0072B2", "#D55E00", "#009E73")      # x, y, z (colour-blind safe)
PANEL = (2.05, 1.70)                              # inches

plt.rcParams.update({
    "font.family": "STIXGeneral", "mathtext.fontset": "stix", "font.size": 7,
    "axes.linewidth": 0.5, "axes.labelsize": 7, "axes.titlesize": 7,
    "xtick.labelsize": 6.5, "ytick.labelsize": 6.5,
    "xtick.major.width": 0.5, "ytick.major.width": 0.5,
    "xtick.major.size": 2.5, "ytick.major.size": 2.5,
    "legend.fontsize": 6, "lines.linewidth": 0.8,
    "axes.spines.top": False, "axes.spines.right": False,
    "pdf.fonttype": 42, "savefig.dpi": 300,
})


def load(run):
    with open(os.path.join(ROOT, "logs", f"log_{run}.csv"), newline="") as f:
        return [{k: float(v) for k, v in r.items()} for r in csv.DictReader(f)]


def six(ax, it, R, keys, labels):
    for i, (k, lab) in enumerate(zip(keys, labels)):
        ax.plot(it, [r[k] for r in R], color=COLOURS[i % 3],
                linestyle="-" if i < 3 else (0, (3.5, 1.5)), label=lab)
    ax.axhline(0.0, color="0.6", linewidth=0.4, zorder=0)
    ax.legend(loc="upper right", ncol=2, frameon=False, handlelength=2.0,
              columnspacing=0.8, handletextpad=0.4, borderaxespad=0.2)


def finish(ax, ylabel):
    ax.set_xlim(0, 600)
    ax.set_xticks([0, 100, 200, 300, 400, 500, 600])
    ax.set_xlabel("iteration")
    ax.set_ylabel(ylabel)
    ax.grid(True, color="0.85", linewidth=0.3)


def panels(run):
    R = load(run)
    it = [r["iter"] for r in R]
    figs = []
    f, ax = plt.subplots(figsize=PANEL, layout="constrained")
    six(ax, it, R, ("vx", "vy", "vz", "wx", "wy", "wz"),
        (r"$v_x$", r"$v_y$", r"$v_z$", r"$\omega_x$", r"$\omega_y$", r"$\omega_z$"))
    finish(ax, r"$\mathbf{v}$ (m/s),  $\boldsymbol{\omega}$ (rad/s)")
    figs.append(f)
    f, ax = plt.subplots(figsize=PANEL, layout="constrained")
    six(ax, it, R, ("dtx_m", "dty_m", "dtz_m", "dthux_rad", "dthuy_rad", "dthuz_rad"),
        (r"$\Delta T_x$", r"$\Delta T_y$", r"$\Delta T_z$",
         r"$\Delta\omega_x$", r"$\Delta\omega_y$", r"$\Delta\omega_z$"))
    finish(ax, r"$\Delta\mathbf{T}$ (m),  $\Delta\boldsymbol{\omega}$ (rad)")
    figs.append(f)
    f, ax = plt.subplots(figsize=PANEL, layout="constrained")
    ax.semilogy(it, [r["e2"] for r in R], color="#000000")
    ax.set_ylim(1e7, 1e12)                        # same decades in all six figures
    ax.yaxis.set_major_locator(LogLocator(base=10, numticks=8))
    ax.yaxis.set_minor_locator(LogLocator(base=10, subs=range(2, 10), numticks=60))
    ax.yaxis.set_minor_formatter(NullFormatter())
    finish(ax, r"$\|\mathbf{e}\|^2$")
    figs.append(f)
    return R, figs


def main():
    os.makedirs(PREVIEW, exist_ok=True)
    for num, run in FIGURES.items():
        R, figs = panels(run)
        pngs = []
        for f, p in zip(figs, "abc"):
            f.savefig(os.path.join(OUT, f"fig{num}{p}.pdf"))
            pngs.append(os.path.join(PREVIEW, f"fig{num}{p}.png"))
            f.savefig(pngs[-1], dpi=150)
            plt.close(f)
        ims = [Image.open(q) for q in pngs]           # the three panels side by side
        sheet = Image.new("RGB", (sum(i.width for i in ims) + 20, max(i.height for i in ims)), "white")
        x = 0
        for i in ims:
            sheet.paste(i, (x, 0))
            x += i.width + 10
        sheet.save(os.path.join(PREVIEW, f"fig{num}.png"))
        print(f"Figure {num.replace('_', '.')}: {run}, iterations {int(R[0]['iter'])}-{int(R[-1]['iter'])}, "
              f"|e|^2 {R[0]['e2']:.3g} -> {R[-1]['e2']:.3g}")


if __name__ == "__main__":
    main()

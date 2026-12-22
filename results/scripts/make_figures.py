"""Figures 4.3-4.5 and 4.7-4.9 of Chapter 4, redrawn from the logs of the reruns, in the
style of the ViSP plot window used for the other chapters (colours, legend and axes).

Usage (from the repository root):  python3 -I results/scripts/make_figures.py
Reads results/logs/log_<run>.csv; writes one vector PDF per panel to results/figures/
(fig4_<n>a.pdf: camera velocity, fig4_<n>b.pdf: pose error, fig4_<n>c.pdf: squared error norm ||e||^2)
and PNG previews to results/figures/preview/. Each panel is drawn at its printed size,
a third of a 16 cm text width.
"""
import csv
import math
import os

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
from matplotlib.font_manager import FontProperties  # noqa: E402
from matplotlib.ticker import FormatStrFormatter, FuncFormatter, MaxNLocator, MultipleLocator  # noqa: E402
from PIL import Image  # noqa: E402

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
OUT = os.path.join(ROOT, "figures")
PREVIEW = os.path.join(OUT, "preview")

FIGURES = {          # figure number -> run
    "4_3": "v1_clean", "4_4": "v2_clean", "4_5": "v3fo_clean",
    "4_7": "v1_occ", "4_8": "v2_occ", "4_9": "v3fo_occ",
}
# vpColor::purple, green, red, orange, cyan, blue: the colours of the ViSP plot window
VISP = ("#800080", "#00FF00", "#FF0000", "#FFA500", "#00FFFF", "#0000FF")
PANEL = (2.05, 1.70)                              # inches
LEGEND = FontProperties(family="STIXGeneral", style="italic", size=8)
ITALIC = FontProperties(family="STIXGeneral", style="italic", size=6.5)

plt.rcParams.update({
    "font.family": "DejaVu Sans", "font.size": 6, "mathtext.fontset": "stix",
    "axes.linewidth": 0.6, "xtick.labelsize": 6, "ytick.labelsize": 6,
    "xtick.major.size": 0, "ytick.major.size": 2, "ytick.major.width": 0.6,
    "axes.spines.top": False, "axes.spines.right": False,
    "pdf.fonttype": 42, "savefig.dpi": 300,
})


def load(run):
    with open(os.path.join(ROOT, "logs", f"log_{run}.csv"), newline="") as f:
        return [{k: float(v) for k, v in r.items()} for r in csv.DictReader(f)]


def axes_common(ax, unit, y_axis_at, name):
    ax.set_xlim(0, 650)
    ax.xaxis.set_major_locator(MultipleLocator(100))
    ax.yaxis.set_major_locator(MaxNLocator(nbins=9))
    ax.grid(True, color="0.72", linewidth=0.4, linestyle="-.")
    ax.spines["bottom"].set_visible(False)
    ax.annotate("", xy=(1.0, y_axis_at), xytext=(0.0, y_axis_at),
                xycoords=("axes fraction", "data"), textcoords=("axes fraction", "data"),
                arrowprops=dict(arrowstyle="-|>", linewidth=0.6, color="black",
                                mutation_scale=6, shrinkA=0, shrinkB=0))
    ax.text(0.03, 0.985, unit, transform=ax.transAxes, va="top", ha="left", fontsize=6,
            bbox=dict(facecolor="white", edgecolor="none", pad=0.6))
    ax.set_xlabel("iteration", loc="right", fontproperties=ITALIC, labelpad=1)
    ax.set_ylabel(name, fontproperties=ITALIC, labelpad=2)


def six_curves(R, keys, labels, unit, name):
    f, ax = plt.subplots(figsize=PANEL, layout="constrained")
    it = [r["iter"] for r in R]
    for k, lab, c in zip(keys, labels, VISP):
        ax.plot(it, [r[k] for r in R], color=c, linewidth=1.0, label=lab)
    lo = min(min(r[k] for r in R) for k in keys)
    hi = max(max(r[k] for r in R) for k in keys)
    span = hi - lo
    ax.set_ylim(lo - 0.08 * span, hi + 0.80 * span)       # room for the legend above the curves
    ax.yaxis.set_major_formatter(FormatStrFormatter("%.2f"))
    axes_common(ax, unit, 0.0, name)
    ax.legend(loc="upper right", prop=LEGEND, labelcolor="linecolor", frameon=False,
              markerfirst=False, handlelength=1.8, handletextpad=0.5, labelspacing=0.15,
              borderaxespad=0.1)
    for line in ax.get_legend().get_lines():
        line.set_linewidth(1.6)
    return f


def error_curve(R):
    f, ax = plt.subplots(figsize=PANEL, layout="constrained")
    e = [r["e2"] for r in R]                          # sum of squares, as logged by the program
    ax.plot([r["iter"] for r in R], e, color="#0000FF", linewidth=1.0, label=r"$\|e\|^2$")
    ax.set_ylim(0, 1.5 * max(e))
    p = int(math.floor(math.log10(1.5 * max(e))))    # power of ten shown above the axis, as in ViSP
    ax.yaxis.set_major_formatter(FuncFormatter(lambda v, _: f"{v / 10 ** p:.2f}"))
    ax.text(0.0, 1.0, rf"$\times 10^{{{p}}}$", transform=ax.transAxes, va="bottom", ha="center", fontsize=6)
    axes_common(ax, "", 0.0, "feature error")
    leg = ax.legend(loc="center right", frameon=False, markerfirst=False, handlelength=2.2,
                    handletextpad=0.4, borderaxespad=0.2, labelcolor="linecolor",
                    prop=FontProperties(family="STIXGeneral", size=8))
    for line in leg.get_lines():
        line.set_linewidth(0.8)
    return f


def panels(run):
    R = load(run)
    return R, [
        six_curves(R, ("vx", "vy", "vz", "wx", "wy", "wz"),
                   ("vx", "vy", "vz", "wx", "wy", "wz"), "v(m/s),w(rad/s)", "camera velocity"),
        six_curves(R, ("dtx_m", "dty_m", "dtz_m", "dthux_rad", "dthuy_rad", "dthuz_rad"),
                   ("dx", "dy", "dz", "drx", "dry", "drz"), "d(m),dr(rad)", "pose error"),
        error_curve(R),
    ]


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
        print(f"Figure {num.replace('_', '.')}: {run}, iterations {int(R[0]['iter'])}-{int(R[-1]['iter'])}")


if __name__ == "__main__":
    main()

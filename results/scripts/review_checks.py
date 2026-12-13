"""Checks of the external review of the revised Chapter 4, from the logs and maps of the seven reruns.

Usage (from the repository root):  python3 -I results/scripts/review_checks.py
Reads results/logs/log_<run>.csv and results/maps/pgm/[gw]map_<run>_<it>.pgm; needs numpy only.

Map encoding (saveMaps() in rerun/V3_tutorial-viewer.cpp):
  wmap value = round(255 * mean of the four scale weights);  gmap value = round(255 * G / (3 * mean G)), clipped at 255.
  The ten-pixel border carries no measurement; the interior holds the N = 66000 positions.
"""
import csv
import math
import os
from collections import deque

import numpy as np

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
TS = 0.04                                   # robot.setSamplingTime(0.04)
K = ("dtx_m", "dty_m", "dtz_m", "dthux_rad", "dthuy_rad", "dthuz_rad")
B, H, W = 10, 240, 320
INT = np.zeros((H, W), bool)
INT[B:H - B, B:W - B] = True
N = int(INT.sum())


def log(run):
    with open(os.path.join(ROOT, "logs", f"log_{run}.csv"), newline="") as f:
        return [{k: float(v) for k, v in r.items()} for r in csv.DictReader(f)]


def pgm(name):
    data = open(os.path.join(ROOT, "maps", "pgm", name + ".pgm"), "rb").read()
    parts, i = [], 0
    while len(parts) < 4:
        while data[i:i + 1].isspace():
            i += 1
        j = i
        while not data[j:j + 1].isspace():
            j += 1
        parts.append(data[i:j].decode())
        i = j
    w, h = int(parts[1]), int(parts[2])
    return np.frombuffer(data[i + 1:i + 1 + w * h], dtype=np.uint8).reshape(h, w).astype(int)


def tnorm(r, ref=None):
    ref = ref or {k: 0.0 for k in K}
    return math.sqrt(sum((r[k] - ref[k]) ** 2 for k in K[:3]))


def rnorm(r):
    return math.sqrt(sum(r[k] ** 2 for k in K[3:]))


def predicted(R, a, b):
    """Contraction over iterations a..b if the step along the error were exactly lambda_k * Ts."""
    p = 1.0
    for k in range(a, b):
        p *= 1 - R[k - 1]["lambda"] * TS
    return p


def dilate(m, r):
    """Dilation by a (2r+1) x (2r+1) square, the shape of the filter support."""
    out = m.copy()
    for _ in range(r):
        p = np.pad(out, 1)
        acc = np.zeros_like(out)
        for di in (-1, 0, 1):
            for dj in (-1, 0, 1):
                acc |= p[1 + di:1 + di + H, 1 + dj:1 + dj + W]
        out = acc
    return out


def largest_component(m):
    lab = np.zeros(m.shape, int)
    best, best_n, n = 0, 0, 0
    for s in zip(*np.nonzero(m)):
        if lab[s]:
            continue
        n += 1
        lab[s] = n
        q, size = deque([s]), 0
        while q:
            a, b = q.popleft()
            size += 1
            for da in (-1, 0, 1):
                for db in (-1, 0, 1):
                    x, y = a + da, b + db
                    if 0 <= x < H and 0 <= y < W and m[x, y] and not lab[x, y]:
                        lab[x, y] = n
                        q.append((x, y))
        if size > best:
            best, best_n = size, n
    return lab == best_n


def pct(m):
    return 100.0 * (m & INT).sum() / N


def main():
    print("1. Clean scene: composition of the pose error, iterations 200 -> 600 (component ratios 600/200)")
    for run in ("v1_clean", "v2_clean", "v3fo_clean", "v3sum_clean"):
        R = log(run)
        print(f"   {run:11s} " + " ".join(f"{R[599][k] / R[199][k]:6.3f}" for k in K))

    print("\n2. Effective rate factor kappa = ln(measured contraction) / ln(prod(1 - lambda_k Ts))  (kappa = 1: the gain law alone)")
    for run in ("v1_clean", "v2_clean", "v3fo_clean", "v3sum_clean"):
        R = log(run)
        out = []
        for a, b in ((200, 400), (400, 600)):
            lp = math.log(predicted(R, a, b))
            out.append(f"{a}-{b}: |dT| {math.log(tnorm(R[b - 1]) / tnorm(R[a - 1])) / lp:.2f}, "
                       f"|dw| {math.log(rnorm(R[b - 1]) / rnorm(R[a - 1])) / lp:.2f}")
        print(f"   {run:11s} " + ";  ".join(out))
    for run in ("v1_occ", "v2_occ", "v3fo_occ"):
        R = log(run)
        ref = R[-1]                         # distance to the run's own equilibrium
        out = []
        for a in range(10, 300, 20):
            b = a + 20
            if max(R[k - 1]["lambda"] for k in range(a, b)) >= 5:
                continue                    # damped, nonlinear start
            if tnorm(R[b - 1], ref) < 20e-6:
                break                       # equilibrium reached
            c = (tnorm(R[b - 1], ref) / tnorm(R[a - 1], ref))
            out.append(f"{a}-{b}: {math.log(c) / math.log(predicted(R, a, b)):.2f} "
                       f"({c ** (1 / 20):.3f}/it)")
        print(f"   {run:11s} " + "  ".join(out))

    print("\n3. Occluder band (Variant 3, occluded scene)")
    for it in (600, 1):
        g, w = pgm(f"gmap_v3fo_occ_{it}"), pgm(f"wmap_v3fo_occ_{it}")
        Z = largest_component((g == 0) & INT)        # positions whose whole 9x9 support lies in the occluder
        rej = (w <= 2) & INT                         # mean weight <= 0.01
        near, far = rej & dilate(Z, 14), rej & ~dilate(Z, 14)
        print(f"   it {it}: zero-G set {pct(Z):.2f}%, zero set + 4 px (occluder, lower bound) {pct(dilate(Z, 4)):.2f}%, "
              f"+ 8 px {pct(dilate(Z, 8)):.2f}%;  rejected {pct(rej):.2f}% = {pct(near):.2f}% around the occluder + {pct(far):.2f}% elsewhere")
        if it == 600:
            for r in (4, 6, 8, 10):
                D = dilate(Z, r) & INT
                print(f"      zero set + {r:2d} px: Jaccard with the rejected set around the occluder "
                      f"{(near & D).sum() / (near | D).sum():.3f}")
        else:
            O = dilate(Z, 4) & INT
            wc = pgm("wmap_v3fo_clean_1")
            for nm, wm in (("occluded run", w), ("clean run, same positions", wc)):
                v = wm[O] / 255.0
                print(f"      occluder positions at iteration 1, {nm}: mean weight {v.mean():.3f}, "
                      f"below a quarter {100 * (v < 0.25).mean():.1f}%, rejected {100 * (wm[O] <= 2).mean():.1f}%")

    print("\n4. Variant 3 weights against the structure measure G (clean scene; occluded scene outside the occluder)")
    edges = [0, 1, 9, 26, 51, 85, 128, 192, 255, 256]
    names = ["G=0", "<0.1", "0.1-0.3", "0.3-0.6", "0.6-1", "1-1.5", "1.5-2.25", "2.25-3", ">=3"]
    for tag in ("clean_1", "clean_600", "occ_1"):
        g, w = pgm(f"gmap_v3fo_{tag}"), pgm(f"wmap_v3fo_{tag}") / 255.0
        m = INT.copy()
        if tag.startswith("occ"):
            m &= ~dilate(largest_component((g == 0) & INT), 14)
        gv, wv = g[m].astype(float), w[m]
        bins = []
        for a, b, nm in zip(edges[:-1], edges[1:], names):
            s = (gv >= a) & (gv < b)
            bins.append(f"{nm} {wv[s].mean():.2f}/{100 * (wv[s] <= 0.01).mean():.0f}%")
        print(f"   {tag:9s} mean weight / rejected, by G/mean G:  " + "  ".join(bins))
        print(f"   {'':9s} below a quarter: {100 * (wv < 0.25).mean():.1f}% of positions carrying "
              f"{100 * (gv[wv < 0.25] ** 2).sum() / (gv ** 2).sum():.1f}% of sum G^2;  "
              f"sum(w^2 G^2)/sum(G^2) = {(wv ** 2 * gv ** 2).sum() / (gv ** 2).sum():.3f}")

    print("\n5. Section 4.4.2 statistics on the new maps: mean |grad G| / mean G (central differences) and "
          "share of positions within a tenth of their 9x9 local mean")
    for name in ("gmap_v3sum_clean_1", "gmap_v3sum_clean_600", "gmap_v3fo_clean_1", "gmap_v3fo_clean_600"):
        g = pgm(name)[B:H - B, B:W - B].astype(float)
        gy, gx = np.gradient(g)
        c = np.pad(g, ((1, 0), (1, 0))).cumsum(0).cumsum(1)
        m9 = (c[9:, 9:] - c[:-9, 9:] - c[9:, :-9] + c[:-9, :-9]) / 81.0
        print(f"   {name:21s} {100 * np.hypot(gx, gy)[1:-1, 1:-1].mean() / g.mean():5.1f}%   "
              f"{100 * (np.abs(g[4:-4, 4:-4] - m9) <= 0.1 * m9).mean():5.1f}%")


if __name__ == "__main__":
    main()

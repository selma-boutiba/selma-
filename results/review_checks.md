# Checks of the external review of the revised Chapter 4

All numbers below are reproduced by `python3 -I results/scripts/review_checks.py` from the seven logs in `results/logs/` and the twelve maps in `results/maps/pgm/`. The reviewer saw only `revision/chapter4_revised_passages.tex`, not these data.

## 1. Clean scene: composition of the pose error (review item 1)

Ratio of each component of the pose error at iteration 600 to its value at iteration 200:

| Run | $\Delta T_x$ | $\Delta T_y$ | $\Delta T_z$ | $\Delta\omega_x$ | $\Delta\omega_y$ | $\Delta\omega_z$ |
|---|---|---|---|---|---|---|
| V1 | 0.520 | 0.513 | 0.497 | 0.524 | 0.440 | 0.521 |
| V2 | 0.398 | 0.401 | 0.418 | 0.439 | 0.445 | 0.404 |
| V3 | 0.464 | 0.458 | 0.489 | **1.039** | 0.510 | 0.484 |
| V3, summed $G$ | 0.456 | 0.448 | 0.491 | 0.528 | 0.521 | 0.476 |

The composition is nearly frozen (the reviewer's `VERIFY` holds), except the small $\Delta\omega_x$ of V3.

## 2. Effective rate factor $\kappa$ (review items 1 and 2)

$\kappa=\ln(\text{measured contraction})/\ln\prod_k(1-\lambda_kT_s)$, with the logged gains and $T_s=0.04$ s (`robot.setSamplingTime(0.04)`). $\kappa=1$ means the gain law alone sets the rate, which is what the review's first-order argument predicts for every variant.

| Run | Clean, it. 200–400 ($\|\Delta\mathbf t\|$, $\|\Delta\boldsymbol\omega\|$) | Clean, it. 400–600 | Occluded (distance to the run's own equilibrium, 20-iteration windows with $\lambda<5$) |
|---|---|---|---|
| V1 | 1.14, 1.12 | 1.15, 1.12 | 1.14 (it. 50–70) |
| V2 | 0.55, 0.51 | 0.52, 0.49 | 0.46–0.64 (it. 90–190; 0.931–0.958 per iteration) |
| V3 | 0.76, 0.71 | 0.75, 0.71 | 0.80–0.87 (it. 50–110; 0.920–0.929 per iteration) |
| V3, summed $G$ | 0.69, 0.62 | 0.67, 0.61 | – |

Under occlusion $1-\lambda T_s\simeq0.912$. The weighted variants converge at about one half (V2) and three quarters (V3) of the rate the gain prescribes, in both scenes; the unweighted variant at 1.12–1.15 times that rate. The first-order step therefore depends on $\mathbf D$; $\kappa\neq1$ for V1 shows that the interaction matrix is not the exact Jacobian along the direction of the error.

## 3. Occluder band (review item 4)

`Z` = largest connected set where the 8-bit $G$ map is zero (positions whose whole $9\times9$ support lies in the occluder; `kersize = 9`, half-width 4 px). `Z + 4 px` is a lower bound on the occluder itself. Rejected = mean weight $\le0.01$.

| Iteration | `Z` | `Z + 4 px` | `Z + 8 px` | Rejected | around the occluder | elsewhere |
|---|---|---|---|---|---|---|
| 600 (desired pose) | 4.52 % | 6.20 % | 8.05 % | 9.45 % | 8.17 % | 1.28 % |
| 1 (initial pose) | 5.70 % | 7.63 % | 9.73 % | 4.17 % | 1.83 % | 2.35 % |

- At iteration 600 the rejected set around the occluder coincides best with `Z + 8 px`, i.e. the occluder widened by one 4-px half-width (Jaccard index 0.757, 0.851, 0.880 and 0.857 for `Z` + 4, 6, 8 and 10 px). The reviewer's explanation of the band holds; their figures (5.80 % for the zero set, 7.6 % for the occluder at the desired pose) do not.
- At iteration 1 the occluder positions (`Z + 4 px`) carry a mean weight of 0.367, against 0.848 for the same positions in the clean run. Of them, 55.6 % are held below a quarter weight (clean run: 5.6 %), and 16.9 % are rejected outright (clean run: 1.4 %).
  - The occluder therefore already stands out at iteration 1, as a dark region, although it is not yet rejected.
  - The chapter's "almost indistinguishable" and "under a tenth" (from $4.2-3.5=0.7$ %) do not hold. The subtraction is invalid because the occluder also changes the robust scale and hence the rejections elsewhere.
- The chapter's 7.4 % (initial pose) and 5.80 % (desired pose) need a direct count of the occluder in the rendered images (experiment C2).

## 4. Variant 3 weights against $G$ (review item 3)

Mean weight / share rejected, by $\bar G=G/\text{mean}\,G$ (clean scene; occluded scene outside the occluder):

| Run | $G=0$ | $<0.1$ | 0.1–0.3 | 0.3–0.6 | 0.6–1 | 1–1.5 | 1.5–2.25 | 2.25–3 | $\ge3$ |
|---|---|---|---|---|---|---|---|---|---|
| clean, it. 1 | 0.56 / 10 % | 0.55 / 17 % | 0.55 / 9 % | 0.70 / 0 % | 0.86 / 0 % | 0.93 / 0 % | 0.97 / 0 % | 0.98 / 0 % | 0.99 / 0 % |
| clean, it. 600 | 0.99 / 0 % | 0.69 / 2 % | 0.64 / 3 % | 0.72 / 1 % | 0.76 / 0 % | 0.80 / 0 % | 0.82 / 0 % | 0.84 / 0 % | 0.91 / 0 % |
| occluded, it. 1 | 0.59 / 8 % | 0.58 / 13 % | 0.54 / 8 % | 0.71 / 0 % | 0.87 / 0 % | 0.94 / 0 % | 0.97 / 0 % | 0.98 / 0 % | 0.99 / 0 % |

- At iteration 1 every outright rejection of V3 lies at $\bar G<0.3$. The 13.6 % of positions held below a quarter weight carry 0.5 % of $\sum G^2$, and the weights retain $\sum w^2G^2/\sum G^2=0.932$ (0.940 on the occluded scene outside the occluder).
- At iteration 600 on the clean scene this falls to 0.759.
- The Variant 2 half of the test (experiment C1) is still missing.

## 5. Section 4.4.2 statistics on the new maps (review item 7)

Mean $|\nabla G|$ / mean $G$ (central differences), and share of positions within a tenth of their $9\times9$ local mean:

| Map | Gradient ratio | Within a tenth |
|---|---|---|
| summed $G$, it. 1 | 6.3 % | 62.4 % |
| summed $G$, it. 600 | 7.3 % | 55.9 % |
| first-order $G$, it. 1 | 26.3 % | 18.2 % |
| first-order $G$, it. 600 | 26.8 % | 17.4 % |

Chapter: 6.2 %, 62.8 %, 26.2 %, 18.8 %. The iteration-1 maps reproduce them within the choice of difference operator; $G$ depends only on the image, which the principal-point correction does not change.

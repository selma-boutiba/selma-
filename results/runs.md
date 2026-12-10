# Chapter 4 reruns: results

All runs use the `rerun/` files (commit `7ba0590`): corrected principal point, 600 iterations.
The values are those printed by the programs at iteration 600 (`### it 600` lines and the
last iteration block). The seven `log_*.csv` files are still pending.

## Pose error and control quantities at iteration 600

| Run | $\Delta T_x$ (mm) | $\Delta T_y$ (mm) | $\Delta T_z$ (mm) | $\Delta\omega_x$ (deg) | $\Delta\omega_y$ (deg) | $\Delta\omega_z$ (deg) | $\|\Delta\mathbf t\|$ (mm) | $\|\Delta\boldsymbol\omega\|$ (deg) | $\|\mathbf e\|^2$ | $\lambda$ | $\mu$ | $\|\mathbf v\|$ |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `v1_clean` | −0.0525907 | −0.0986361 | −0.748228 | 0.160347 | −0.0765575 | −0.00617542 | 0.756532 | 0.177793 | 3.81603e7 | 0.0219641 | 2.40621e−19 | 1.25918e−4 |
| `v2_clean` | −0.0329908 | −0.117341 | −0.992783 | 0.47187 | −0.219761 | −0.0307662 | 1.00024 | 0.521443 | 8.82873e7 | 0.0500819 | 1.4831e−17 | 3.5507e−4 |
| `v3fo_clean` | −0.0409045 | −0.0874722 | −1.19947 | −0.0194349 | −0.300624 | 0.0142579 | 1.20335 | 0.301589 | 5.66391e7 | 0.0325694 | 1.7251e−18 | 2.01557e−4 |
| `v3sum_clean` | −0.0306259 | −0.0760693 | −1.01141 | 0.454537 | −0.222355 | −0.0192214 | 1.01473 | 0.506374 | 6.1425e7 | 0.0362757 | 2.95694e−18 | 3.13631e−4 |
| `v1_occ` | 0.640492 | 0.0855862 | −1.06858 | 0.267822 | −1.4761 | −0.026901 | 1.24877 | 1.50044 | 1.54825e10 | 2.30617 | 3.0506e−9 | 6.46104e−6 |
| `v2_occ` | −0.000416561 | 0.00177673 | 0.00171548 | 0.0115355 | 0.00850927 | −0.000566675 | 0.00250463 | 0.0143456 | 1.57339e10 | 2.19261 | 2.36991e−9 | 3.03563e−6 |
| `v3fo_occ` | 0.00131004 | 0.00132613 | 0.00155305 | 0.0115506 | 0.00650746 | −0.000539024 | 0.00242627 | 0.0132686 | 1.57316e10 | 2.19219 | 2.36762e−9 | 7.47398e−6 |

The average time per iteration was 552, 547, 430 and 445 ms (clean: V1, V2, V3, V3 summed) and 531, 463 and 484 ms
(occluded). These figures depend on machine load and on the displays.

## Initial intensity error

| Scene | Printed `Ne` | $\|\mathbf e_I\|^2$ at iteration 1 | RMS (grey levels) |
|---|---|---|---|
| clean | 45.0095 | $4.0367\times10^{8}$ | 72.50 |
| occluded | 45.0219 | $4.0588\times10^{8}$ | 72.70 |

The program prints `Ne` as $5.23\log_{10}N_e$, so $N_e = 10^{\texttt{Ne}/5.23}$.

## Derived quantities

- **RMS feature error per component at iteration 600** ($P=264\,000$): 12.0, 18.3 and 14.6
  (clean); 242.2, 244.1 and 244.1 (occluded).
- **RMS intensity error at iteration 600**, from $\lambda=\|\mathbf e_I\|^2/N_e^{0.8}$: 1.48, 2.24
  and 1.80 (clean); 15.21, 14.83 and 14.83 (occluded).
- **Share of depth in the translational error**, $|\Delta T_z|/\|\Delta\mathbf t\|$: 0.989, 0.993
  and 0.997 (clean).
- **Gain ratio, occluded over clean, at iteration 600**: 105.0 (V1), 43.8 (V2) and 67.3 (V3).
- **Damping:** $\mu=\lambda^5N_e^{-1.2}$ holds identically in every run. The ratio of the
  damping between the two scenes is therefore
  $(\lambda_{occ}/\lambda_{clean})^5\,(N_e^{clean}/N_e^{occ})^{1.2}$, with
  $(N_e^{clean}/N_e^{occ})^{1.2}=0.99347$ for all three variants.
- **Ablation of the measure (clean scene, Section 4.4.4):** the summed $G$ (run 7) ends at
  1.015 mm and 0.506° with $\|\mathbf e\|^2=6.14\times10^{7}$. The first-order $G$ (run 3) ends
  at 1.203 mm and 0.302° with $5.66\times10^{7}$.
- **Occluded scene:** V1 lies 499 (against V2) and 515 (against V3) times further from the
  desired pose in translation, and 105 and 113 times in rotation. Its feature error is lower
  by 1.60 % (against V2) and 1.58 % (against V3). At iteration 600 the commanded velocity of
  V3 is 2.46 times that of V2.

## Weight statistics of Variant 3

These are computed from the 8-bit weight maps over the $N=66\,000$ interior positions, each
position carrying the mean $\bar w_p$ of its four scale weights. This is the method that
reproduces the iteration-1 rows of the original Table 4.3 exactly.

| Scene | Iteration | $\bar w$ | $\bar w_p\le0.01$ | $\bar w_p<0.25$ | $\bar w_p\ge0.99$ |
|---|---|---|---|---|---|
| clean | 1 | 0.768237 | 3.4636 % | 13.5500 % | 24.6697 % |
| clean | 600 | 0.760797 | 0.9303 % | 6.4470 % | 18.5485 % |
| clean, summed $G$ (run 7) | 1 | 0.809142 | 4.5348 % | 11.8712 % | 22.7258 % |
| clean, summed $G$ (run 7) | 600 | 0.729617 | 2.4667 % | 11.3182 % | 23.5288 % |
| occluded | 1 | 0.750531 | 4.1742 % | 16.0076 % | 26.8106 % |
| occluded | 600 | 0.719233 | 9.4470 % | 14.1727 % | 17.8091 % |

The console also prints exact (not 8-bit) values at iteration 600:

| Scene | Count | Mean | $\le0.01$ | $<0.25$ | $\ge0.99$ |
|---|---|---|---|---|---|
| clean | over $N$ | 0.76076 | 0.933333 % | 6.70758 % | 18.7152 % |
| clean | over $P$ | 0.76076 | 11.0489 % | 15.6367 % | 35.6686 % |
| clean, summed $G$ | over $N$ | 0.72958 | 2.4697 % | 11.6333 % | 23.6818 % |
| clean, summed $G$ | over $P$ | 0.72958 | 14.9235 % | 19.5602 % | 37.3144 % |
| occluded | over $N$ | 0.719216 | 9.45 % | 14.4091 % | 17.9758 % |
| occluded | over $P$ | 0.719216 | 18.0015 % | 21.4038 % | 35.9193 % |

## Maps

`maps/` holds the twelve maps of runs 3, 6 and 7 as lossless PNG (320 × 240), ready for Figures
4.1 and 4.10:

- `wmap_v3fo_clean_1.png` and `wmap_v3fo_clean_600.png`: Figure 4.10 (a, b)
- `wmap_v3fo_occ_1.png` and `wmap_v3fo_occ_600.png`: Figure 4.10 (c, d)
- `gmap_v3sum_clean_600.png`: Figure 4.1 (a)
- `gmap_v3fo_clean_600.png`: Figure 4.1 (b)
- the other `gmap_*` files: structure maps at iterations 1 and 600 for both scenes

## Per-iteration logs

All seven `log_*.csv` files: 600 rows each. The pose error of row $k$ is measured after the
velocity of iteration $k$ has been applied. $\|\mathbf v\|$ is the norm of the commanded
velocity screw, the quantity printed as `|Tc|`.

| Run | $\|\mathbf v\|$ at it. 1 | $\|\mathbf e\|^2$ decrease (decades) | $\|\mathbf v\|<10^{-3}$ from it. | $\|\mathbf v\|<10^{-5}$ from it. | Change of $\|\Delta\mathbf t\|$, $\|\Delta\boldsymbol\omega\|$ over it. 400–600 | Median $\|\mathbf v\|$, it. 400–600 |
|---|---|---|---|---|---|---|
| `v1_clean` | 1.06 | 3.96 | 186 | – | 22.0 %, 21.5 % | 1.70e−4 |
| `v2_clean` | 0.573 | 3.60 | 358 | – | 23.3 %, 22.0 % | 5.02e−4 |
| `v3fo_clean` | 0.792 | 3.79 | 244 | – | 21.6 %, 20.5 % | 2.72e−4 |
| `v3sum_clean` | 0.900 | 3.75 | 309 | – | 21.5 %, 19.6 % | 4.26e−4 |
| `v1_occ` | 1.12 | 1.36 | 77 | 119 | 0.002 %, < 0.001 % | 7.72e−6 |
| `v2_occ` | 0.616 | 1.35 | 172 | 279 | 1.9 %, 0.26 % | 4.18e−6 |
| `v3fo_occ` | 0.849 | 1.35 | 101 | 157 | 0.8 %, 0.06 % | 3.72e−6 |

- **Monotonicity:** the feature error decreases at every iteration of every clean run.
- **Cubic law:** between iterations 200 and 600 of the clean runs,
  $d\ln\|\mathbf v\|/d\ln\|\Delta\mathbf t\|$ is 2.65–2.83 (V1), 2.90–3.01 (V2) and
  2.77–2.87 (V3).
- **Geometric phase under occlusion:** the translational error of V3 contracts by 0.90–0.93
  per iteration between iterations 30 and 130 (V2: 0.93–0.96 between iterations 70 and 210),
  down to about 2.4 µm.
- **Variant 1 under occlusion:** its pose error is within 0.1 % of its final value from
  iteration 106. Over iterations 400–600 its pose changes by less than $10^{-4}$ (relative),
  and its feature error and gain by less than $10^{-5}$.
- **Velocity after first falling below $10^{-5}$:** at most $2.5\times10^{-5}$ (V1),
  $1.3\times10^{-5}$ (V2) and $3.2\times10^{-5}$ (V3). Over iterations 400–600 the velocity of
  V2 has interquartile range $3.4$–$7.4\times10^{-6}$ (max $8.7\times10^{-6}$), and that of V3
  $2.8$–$7.4\times10^{-6}$ (max $2.8\times10^{-5}$).

**Transient: Variant 2 leaves the initial pose slowly**

| Scene | Rotational error at it. 50 (V1 / V2 / V3) | Translational error at it. 50 (V1 / V2 / V3) | Milestones |
|---|---|---|---|
| clean | 1.44° / 13.74° / 2.66° | 6.36 / 68.05 / 13.40 mm | $\|\Delta\boldsymbol\omega\|<1^\circ$ at it. 64 / 237 / 108 |
| occluded | 1.73° / 14.86° / 0.93° | 2.73 / 66.00 / 3.74 mm | $\|\Delta\mathbf t\|<10\,\mu$m at it. – / 205 / 124; $\|\Delta\boldsymbol\omega\|<0.02^\circ$ at it. – / 203 / 100 |

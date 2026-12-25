# Chapter 4 reruns

`V1_tutorial-viewer.cpp`, `V2_tutorial-viewer.cpp` and `V3_tutorial-viewer.cpp` replace
`tutorial-viewer.cpp` in the V1, V2 and V3 projects. They are the `point1` files with the
following changes, each marked `[RERUN]` in the code:

- **Settings at the top of each file:** scene (`P1_OCCLUDED`), structure measure
  (`P1_G_FIRST_ORDER`, V3 only), texture file names, and number of iterations (600).
- **Principal point corrected** in `Ihermite()` and `Idhermite()`:
  `convertPoint(cam, j, i, x, y)`.
- **The run stops after 600 iterations** and waits for Enter, so that the windows can be captured.
- **At start-up:** build time, source file, variant, settings and textures (`### build`,
  `### run`, `### textures`).
- **At iteration 600:** pose error in mm and degrees, $\|\mathbf e\|^2$, $\lambda$, $\mu$
  and $\|\mathbf v\|$ (`### it 600`).
- **`log_<run>.csv`:** one line per iteration, holding the iteration, $\|\mathbf e\|^2$,
  $\|\mathbf e_I\|^2$, $\lambda$, $\mu$, the commanded velocity and the pose error.
- **V3 only:** weight and structure maps `wmap_<run>_<iteration>.pgm` and
  `gmap_<run>_<iteration>.pgm` at iterations 1 and 600, and the weight statistics of
  Table 4.3 (`### it 1` and `### it 600`, over $P$ and over $N$).

## Runs

| Run | Project | `P1_OCCLUDED` | `P1_G_FIRST_ORDER` | Run name | Used for |
|---|---|---|---|---|---|
| 1 | V1 | 0 | – | `v1_clean` | Table 4.1, Figures 4.2 and 4.3, §4.7.1 |
| 2 | V2 | 0 | – | `v2_clean` | Table 4.1, Figure 4.4, §4.7.1 |
| 3 | V3 | 0 | 1 | `v3fo_clean` | Table 4.1, Figure 4.5, Table 4.3 (clean), Figure 4.10 (a, b), Figure 4.1 (b) |
| 4 | V1 | 1 | – | `v1_occ` | Table 4.2, Figures 4.6 (a–d) and 4.7, §4.7.2 |
| 5 | V2 | 1 | – | `v2_occ` | Table 4.2, Figures 4.6 (e) and 4.8, §4.7.2 |
| 6 | V3 | 1 | 1 | `v3fo_occ` | Table 4.2, Figure 4.9, Table 4.3 (occluded), Figure 4.10 (c, d), §4.7.2 |
| 7 | V3 | 0 | 0 | `v3sum_clean` | §4.4.4 (ablation of the measure), Figure 4.1 (a) |

## Each run

1. Set the values at the top of the file, then rebuild (Build > Rebuild Solution).
2. Run the program and click twice in the image to start.
3. Check the first lines: `### build` must show the time of this rebuild, and `### run`
   must show the variant and settings you intended.
4. When `Press Enter to close the windows.` appears:
   - capture the plot window and the image windows;
   - copy the console lines that start with `###`;
   - keep `log_<run>.csv` and, for V3, the `.pgm` maps.
   The file names contain the run name, so different runs do not overwrite each other.

## Where the values go

- **Tables 4.1 and 4.2:** the two `### it 600` lines (`dT`, `dw`, `|dT|`, `|dw|`).
- **Table 4.3:** the `### it 1 … over P` and `### it 600 … over P` lines of runs 3 and 6.
- **§4.7.1 and §4.7.2:** `|e|^2`, `lambda`, `mu` and `|v|` from the `### it 600` lines. The full
  histories are in the CSV files.
- **§4.4.4:** run 7 compared with run 3.

## Textures

The settings keep `./peppers.jpg` and `./peppers_o_b.jpg`. Your runs gave
$\|\mathbf e_I\|^2 = 4.06\times10^{8}$ at the first iteration, which is the value reported in
§4.7.1. These files therefore appear to hold the target of the chapter despite their names.
Change the names at the top of each file only if they do not.

## Images for Figures 4.2 and 4.6, and experiment C1 (five runs)

The three programs now also write, at iterations 1 and 600 (blocks marked `[FIG]`):

| File | Content |
|---|---|
| `imgd_<run>.pgm` | desired image $\mathbf I^*$ (written once) |
| `img_<run>_1.pgm`, `img_<run>_600.pgm` | current image $\mathbf I$ |
| `idiff_<run>_1.pgm`, `idiff_<run>_600.pgm` | image error as displayed in the `Idiff` window |

Variant 2 also writes its weight map, `wmap_<run>_1.pgm` and `wmap_<run>_600.pgm`, in the same
format as Variant 3 (block `[C1]`). Nothing else changes: the logs and the `###` lines are the
same as in the earlier runs.

| Run | Project | `P1_OCCLUDED` | `P1_G_FIRST_ORDER` | Gives |
|---|---|---|---|---|
| A | V1 | 0 | – | Figure 4.2 (a)–(d) |
| B | V1 | 1 | – | Figure 4.6 (a)–(d), occluder count at iteration 1 (C2) |
| C | V3 | 1 | 1 | Figure 4.6 (e), occluder count at the desired pose (C2) |
| D | V2 | 0 | – | weight maps for C1; Figure 4.2 (d) for Variant 2 |
| E | V2 | 1 | – | weight maps for C1; Figure 4.6 (e) for Variant 2 |

Runs A, B and C are needed for the figures; D and E settle the `%%% VERIFY (C1)` comments.
Send every `.pgm` file whose name starts with `img`, `idiff`, `imgd` or `wmap_v2`.

The plot window shows the legends `vx` … `wz`, `dx` … `drz` and `||e||^2`, without titles
(block `[FIGSTYLE]` in `init_visp_plot`). This changes only the display.

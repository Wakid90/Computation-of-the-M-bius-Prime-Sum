# The Möbius-Prime Sum

Computation of
```
S(N) = sum_{n<=N} mu(n) * p_n
```
(`mu` = Möbius function, `p_n` = n-th prime) for all `N <= 10^11`, with an exact
structural decomposition.

## Central finding

Write each prime gap as its mean plus a fluctuation, `g_{n+1} = log p_n + e_n`.
Abel summation gives the exact identity `S(N) = A(N) - B(N)` with
```
A(N) = p_N M(N) - sum_{n<N} M(n) log p_n     (smooth-weighted Mertens functional)
B(N) = sum_{n<N} M(n) e_n                     (prime-gap fluctuation term)
```
Computed exactly to `N = 10^9`, the normalized fluctuation `|B(N)|/sqrt(E_N)`
(with `E_N = sum mu(n)^2 p_n^2`) is below `1.5e-5` at the checkpoints from `10^7`
to `10^9` and equals `6.2e-7` at `10^9`. On the self-normalized scale the prime
gaps contribute only in the fifth-to-seventh decimal place: to the computed
resolution, `S(N)` is governed almost entirely by the smooth functional `A(N)`.
This is a negative result, stated as such.

## Reproducibility status (read this)

This artifact supports three distinct levels of verification. They are NOT the
same, and the package is honest about which it provides:

1. **Data consistency + checkpoint validation — FULLY SUPPORTED.**
   The retained trajectory is internally consistent (all 4,995 rows
   `identity_verified=1`; block increments reconstruct the terminal values), and
   the terminal `M(10^8..10^11)` and `p_{10^11}` match published tables
   (OEIS A084237, A006988).

2. **Partial source reproduction — SUPPORTED to 10^9.**
   `code/compute_AB_split_segmented.cpp` regenerates the exact `S`, `B`, `M`
   values from scratch and reproduces the packaged split through `10^9`.
   `compute_empirical_extrema_100m.cpp` and `compute_gap_correlation_100m.cpp`
   regenerate their CSVs through `10^8`.

3. **Full 10^11 trajectory regeneration — SUPPORTED.**
   `code/segmented_runner_100b/mobius_prime_100b_runner_native.cpp` is the
   generator that produced `mobius_prime_100b_trajectory_revised.csv` and the
   terminal summary. It resumes from the embedded verified `10^10` state and
   advances to `10^11` in verified blocks, checking the exact prime-gap/Abel
   identity at every block. It reproduces the documented cross-check
   continuation to the last digit (see that directory's README). The full run is
   long (many core-hours) but regenerates the terminal summary from source; its
   SHA-256 matches the value in the paper.

Any statement about gap irrelevance at `10^11` remains an EXTRAPOLATION from the
exact `10^9` split (item 2), because the `A/B` split itself was computed only to
`10^9`; the runner above produces the trajectory, not the split. The paper labels
this correctly.

## Build

```
./build.sh
```
Compiles all C++ sources into `bin/`, regenerates Figure 3, and builds
`paper/Mobius_Prime_Sum.pdf`. Requires `g++`, `python3` (numpy + matplotlib),
and `pdflatex`. The paper directory is self-contained (figures co-located,
`orcidlink.sty` bundled).

To reproduce the exact A/B split through 1e9 (single-threaded, ~3 min):
```
./bin/compute_AB_split_segmented 1000000000
```
Expected: `S(1e9) = -17222556100223`, `B(1e9) = 197372032`, `M(1e9) = -222`.

## Contents

```
build.sh          one-command build
paper/            manuscript (.tex + co-located figures, compiles standalone)
code/             C++ sources + self-contained Figure 3 generator + its input
data/             CSV outputs, terminal summary, checksums, exact A/B split table
figures/          all figures (pdf + png)
original/         pre-rewrite draft + verification report (provenance/audit trail)
SHA256SUMS.txt    checksums for every file
```

## Terminal values (N = 10^11)

```
p_N    = 2,760,727,302,517
M(N)   = -87,856
S(N)   = -232,607,877,294,603,985
R_E(N) = S(N)/sqrt(E_N) = -0.5993596357
```

## Note on the summary file

`verified_blocks=4500` in `mobius_prime_100b_summary.txt` refers only to the
final leg `10^10 -> 10^11` (4,500 blocks of length 2e7). The full retained
trajectory from `10^8` to `10^11` has 4,995 block-end states, all verified.

## Limitations

- The full `10^11` trajectory is now regenerable from source via
  `code/segmented_runner_100b/` (resumes from the embedded `10^10` state). The
  run is long (many core-hours); the terminal summary hash matches the paper.
- Beyond `10^8`, states are retained every `2e7` indices, so reported extrema
  over `10^8 < N <= 10^11` (e.g. `max|R_E| = 1.2122`) are LOWER BOUNDS on the
  true maxima, not exact.
- `B(10^11)` was not computed exactly; only to `10^9`. Extending it needs the
  same segmented pass with one extra accumulator (accumulate `B` directly —
  never form `A - S`, since both are ~10^13 while `B` ~10^8).
- Whether `|R_E(N)|` is bounded is left open, framed by analogy to the Mertens
  conjecture (Odlyzko–te Riele); the analogous crossover would lie far beyond
  computational range. No conjecture is stated.

## License

Choose before publishing (e.g. MIT for code, CC-BY-4.0 for paper/data) and add a
LICENSE file.

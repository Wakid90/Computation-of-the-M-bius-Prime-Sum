# Verification report for revised preprint

## Structural revision

- Retitled the paper as **The Mobius-Prime Sum: Prime-Gap Transference and Computation to 10^11**.
- Removed "Sharp" from the title, PDF metadata, and manuscript text.
- Reordered the paper around the prime-indexed sum, the monotone-cone identity, the prime-gap decomposition, and the computation.
- Folded the general `V^q` theory into one orientation remark.
- Consolidated the limitation language into a single scope paragraph in the introduction.
- Reduced the independent model to a scale comparison.
- Demoted the arithmetic twist material to an open question.
- Replaced model normalization as the primary statistic with the self-normalized energy `E_N=sum mu(n)^2 p_n^2`.
- Fixed the absolute-versus-conditional convergence wording in the weighted Dirichlet-series section.
- Replaced the old descriptive gap-bin interpretation with an explicitly descriptive statement and no unsupported standard error.

## Numerical verification

- The terminal `N=10^11` summary checksum is:

```text
ee851f175451992b9195928ffe1629a41bb61d183f69d09cf3c4aaca6973db33  mobius_prime_100b_summary.txt
```

- The terminal values in the revised paper agree with the uploaded verified summary:
  - `p_N=2760727302517`
  - `M_N=-87856`
  - `S_N=-232607877294603985`
  - `Q_N=247754953701579144582110673365391267`
  - `E_N=150616951314730861108126385066581451`
  - `R_E=-0.599359635730784435`
  - `R_model=-0.599359636409169005`

- The full retained trajectory file contains 4,995 block-end rows from `10^8` to `10^11`.
- All rows have `identity_verified=1`.
- The large-block `Z_E` diagnostics were recomputed from `delta_S` and `delta_E`:
  - blocks: 4,995
  - mean: -0.0051346109
  - variance: 0.9545958539
  - skewness: 0.0087283644
  - kurtosis: 2.9668503583
  - KS distance: 0.0137129897

## Correlation diagnostics

- Exact index-level gap/Mertens correlations were recomputed through `N=10^8`:
  - `Corr(g_j, M(N)-M(j-1)) = -0.0062884422`
  - `Corr(g_j, (M(N)-M(j-1))/sqrt(N-j+1)) = 0.0132066066`

- Retained checkpoint-scale correlations through `N=10^11` were computed from block data:
  - block gap mass versus block `delta_S`: Pearson `-0.008440`, Spearman `-0.012893`
  - gap mass divided by `log(midpoint)` versus block `delta_S`: Pearson `0.007331`, Spearman `0.011254`

## Build and PDF checks

- Built with `pdflatex` twice without fatal errors.
- Rendered all pages to PNG using the PDF workflow.
- Inspected rendered pages for clipping, missing glyphs, and broken tables.
- PDF inspection reports:
  - 11 pages
  - not encrypted
  - fonts embedded
  - searchable text
- No occurrences of the words `conflict`, `affiliation`, or `funding` appear in the final PDF text.
- No Unicode em dash or en dash appears in the LaTeX source.

## Proposed titles considered

1. The Mobius-Prime Sum: Prime-Gap Transference and Computation to 10^11
2. Prime-Indexed Mobius Sums: Gap Decompositions and Computation to 10^11
3. The Sum sum_{n<=N} mu(n)p_n: Monotone Transference, Prime Gaps, and Computation

The first title was used.

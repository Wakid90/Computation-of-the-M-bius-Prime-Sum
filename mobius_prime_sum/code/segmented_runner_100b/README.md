# Segmented runner: the 10^11 trajectory generator

This directory contains the program that generated the terminal-scale results
of the paper: the retained trajectory to `N = 10^11` and the terminal summary
`mobius_prime_100b_summary.txt`. It resolves the "full 10^11 regeneration"
reproducibility gap.

## Files

- `mobius_prime_100b_runner_native.cpp` — the generator (C++17, std::thread).
- `README_FIRST.txt`, `SOURCE_VERIFICATION.txt` — original packaging notes and
  the cross-implementation verification record.
- `START_100B_NATIVE.bat`, `RUN_100B_NATIVE.ps1` — Windows launchers (download a
  portable compiler, build, run, resume). Not needed on Linux/macOS.

## What it does

Resumes from the embedded verified `N = 10^10` state (or a saved checkpoint) and
advances to the target in blocks (default `2*10^7`). For each block it:
- sieves `mu(n)` over the index range by a segmented radical sieve,
- streams the primes `p_n` over the value range by a segmented bit sieve,
- accumulates `S, M, Q, E` and the block increment,
- **verifies the exact prime-gap/Abel identity**
  `M(N) p_N - M(a) p_a - sum gap*M_local == delta_S`
  and aborts on any mismatch,
- writes an atomic resumable checkpoint after every verified block.

This identity check is what produced the `identity_verified=1` flags in
`data/mobius_prime_100b_trajectory_revised.csv`.

## Build and run (any platform with g++)

```
g++ -O2 -std=c++17 -pthread -o runner mobius_prime_100b_runner_native.cpp

# full run to 10^11 from the embedded 10^10 base (long; many hours, multi-core):
./runner 100000000000 mobius_prime_100b 20000000

# resume: just run the same command again; only the unfinished block repeats.
# thread count: defaults to all cores; override with MOBIUS_THREADS=N.
```

Outputs `mobius_prime_100b_summary.txt` (+ checkpoint). Compare its SHA-256 to
the value recorded in the paper and in `data/mobius_prime_100b_summary_sha256.txt`:
```
ee851f175451992b9195928ffe1629a41bb61d183f69d09cf3c4aaca6973db33
```

## Validation (fast, ~seconds)

Reproduce the documented cross-check continuation `10^10 -> 10^10 + 10^5`:
```
./runner 10000100000 testrun 100000 /tmp/no_checkpoint.txt
cat testrun_summary.txt
```
Expected (matches `SOURCE_VERIFICATION.txt` exactly):
```
p_N=252100427119   M_N=-33392   S_N=-8303752053747501
Q_N=206082575185150508287907532640627
E_N=125283177016633654648803975814313
R_empirical=-0.741870315310556472
```
This was confirmed to reproduce to the last digit during audit.

## Scope note

This runner produces the cumulative trajectory (`S, M, Q, E` per block) and the
block-level identity check. It does NOT compute the smooth/fluctuation split
`A(N) / B(N)`; that is `../compute_AB_split_segmented.cpp`, computed exactly to
`10^9`. Extending the exact `B(N)` to `10^11` means adding one accumulator to the
per-block loop here (accumulate `sum M(n)*(gap - log p_n)` directly).
